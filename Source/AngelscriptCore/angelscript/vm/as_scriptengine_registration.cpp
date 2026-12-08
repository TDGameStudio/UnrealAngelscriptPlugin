/* Maintained Unreal AngelScript fork — transactional semantic registration. */
#include "as_scriptengine.h"
#include "as_context.h"
#include "HAL/UnrealMemory.h"
#include "as_execution_snapshot.h"
#include "as_module.h"
#include "as_namespace.h"
#include "as_property.h"
#include "as_scriptfunction.h"
#include "as_type_id_registry.h"
#include "as_typeinfo.h"
#include "frontend/AST/as_type_context.h"
#include "Containers/Set.h"
#include "Misc/ScopeExit.h"
#include <algorithm>
#include <functional>
#include <vector>

BEGIN_AS_NAMESPACE

// The value dies while its receiving SDK still has callable metadata. Captured
// executable leases may keep this allocation alive afterward, without retaining
// the SDK or invoking destructors from metadata/publication lock scopes.
struct asSScriptGlobalValue
{
 void* Storage = nullptr;
 asCObjectType* Type = nullptr;
 bool Constructed = false;
 bool Reference = false;
 bool Retired = false;
 explicit asSScriptGlobalValue(asCObjectType* InType, bool InReference = false) : Type(InType), Reference(InReference)
 {
  const int32 Size = Reference ? int32(sizeof(void*)) : FMath::Max(4, Type->size);
  const int32 Alignment = Reference ? int32(alignof(void*)) : FMath::Max(1, Type->alignment);
  Storage = FMemory::Malloc(Size, Alignment);
  if (Storage) FMemory::Memzero(Storage, Size);
 }
 ~asSScriptGlobalValue() { FMemory::Free(Storage); }
};

namespace
{
	FString MetadataName(const char* Namespace, const char* Name)
	{
		return FString(UTF8_TO_TCHAR(Namespace)) + TEXT("::") + UTF8_TO_TCHAR(Name);
	}
	FString MetadataTypeName(const asCTypeInfo& Type)
	{
		TArray<FString> Owners;
		for (const asCTypeInfo* Owner = Type.GetDeclarationOwner(); Owner; Owner = Owner->GetDeclarationOwner())
			Owners.Insert(UTF8_TO_TCHAR(Owner->GetName()), 0);
		FString Scope = UTF8_TO_TCHAR(Type.GetNamespace());
		if (!Owners.IsEmpty())
		{
			if (!Scope.IsEmpty()) Scope += TEXT("::");
			Scope += FString::Join(Owners, TEXT("::"));
		}
		return Scope + TEXT("::") + UTF8_TO_TCHAR(Type.GetName());
	}
}


// A replacement keeps the receiving SDK's published generation alive until its
// caller accepts the candidate. Begin/commit/rollback require a quiescent VM.
struct asSDefinitionReplacement
{
	asCScriptEngine& Engine;
	decltype(asCScriptEngine::typesByKey) TypesByKey;
	decltype(asCScriptEngine::typesByName) TypesByName;
	decltype(asCScriptEngine::typesById) TypesById;
	decltype(asCScriptEngine::functionsByKey) FunctionsByKey;
	decltype(asCScriptEngine::functionsById) FunctionsById;
	decltype(asCScriptEngine::globalsByKey) GlobalsByKey;
	decltype(asCScriptEngine::globalsByName) GlobalsByName;
	decltype(asCScriptEngine::globalBindings) Bindings;
	decltype(asCScriptEngine::scriptGlobalStorage) Storage;
	decltype(asCScriptEngine::scriptGlobalValues) Values;
	decltype(asCScriptEngine::scriptGlobalValueKeys) ValueKeys;
	decltype(asCScriptEngine::scriptGlobalStorageLifetimes) Lifetimes;
	decltype(asCScriptEngine::constructedScriptGlobals) Constructed;
	decltype(asCScriptEngine::initializedScriptGlobals) Initialized;
	decltype(asCScriptEngine::initializingScriptGlobals) Initializing;
	decltype(asCScriptEngine::failedScriptGlobalInitializers) Failed;
	decltype(asCScriptEngine::publishedExecutables) Executables;
	decltype(asCScriptEngine::nativeInterfaces) Interfaces;
	TArray<asCDefinitionGraphLease> Sets, HostGraphs;
	TArray<asCExecutableSnapshot*> Snapshots;
	TArray<asCDefinitions*> DeferredRetirement;
	TArray<TPair<asCModule*, FString>> ModuleNames;
	int NextType = 0, NextFunction = 0;
	struct FBackup
	{
		asCDataType Type;
		void* Destination = nullptr;
		std::shared_ptr<void> Copy;
	};
	TArray<FBackup> Backups;
	TMap<asSStableKey, int> ReplacedTypeIds;
	TMap<asSStableKey, int> ReplacedFunctionIds;

	explicit asSDefinitionReplacement(asCScriptEngine& InEngine) : Engine(InEngine)
	{
		std::lock_guard<std::mutex> Registry(Engine.registrationMutex);
		std::lock_guard<std::mutex> Publication(Engine.executablePublicationMutex);
		TypesByKey = Engine.typesByKey; TypesByName = Engine.typesByName; TypesById = Engine.typesById;
		FunctionsByKey = Engine.functionsByKey; FunctionsById = Engine.functionsById;
		GlobalsByKey = Engine.globalsByKey; GlobalsByName = Engine.globalsByName; Bindings = Engine.globalBindings;
		Storage = Engine.scriptGlobalStorage; Values = Engine.scriptGlobalValues; ValueKeys = Engine.scriptGlobalValueKeys;
		Lifetimes = Engine.scriptGlobalStorageLifetimes; Constructed = Engine.constructedScriptGlobals;
		Initialized = Engine.initializedScriptGlobals; Initializing = Engine.initializingScriptGlobals;
		Failed = Engine.failedScriptGlobalInitializers;
		Executables = Engine.publishedExecutables; Interfaces = Engine.nativeInterfaces;
		Sets = Engine.definitionSets; HostGraphs = Engine.admittedHostGraphs;
		Snapshots = Engine.publishedSnapshotLeases;
		for (auto* Snapshot : Snapshots) Snapshot->AddRef();
		NextType = Engine.nextTypeId; NextFunction = Engine.nextFunctionId;
		for (asUINT Index = 0; Index < Engine.scriptModules.GetLength(); ++Index)
			if (auto* Module = Engine.scriptModules[Index])
				ModuleNames.Emplace(Module, UTF8_TO_TCHAR(Module->GetName()));
	}
	~asSDefinitionReplacement()
	{
		Backups.Empty();
		for (auto* Snapshot : Snapshots) Snapshot->Release();
	}
	bool Owns(const asCDefinitions* Set) const
	{
		for (const auto& Lease : Sets) if (Lease.Get() == Set) return true;
		return false;
	}
	bool HasModule(const asCModule* Module) const
	{
		for (const auto& Entry : ModuleNames) if (Entry.Key == Module) return true;
		return false;
	}
	bool KeepsStorage(asSStableKey Key) const
	{
		const auto* Previous = Storage.Find(Key);
		const auto* Current = Engine.scriptGlobalStorage.Find(Key);
		return Previous && Current && Previous->get() == Current->get();
	}
	static bool Compatible(const asCDataType& A, const asCDataType& B)
	{
		if (A.IsPrimitive() || B.IsPrimitive())
			return A.IsPrimitive() && B.IsPrimitive() && A.GetTokenType() == B.GetTokenType();
		const auto* AT = CastToObjectType(A.GetTypeInfo());
		const auto* BT = CastToObjectType(B.GetTypeInfo());
		return AT && BT && AT->GetStableKey() == BT->GetStableKey()
			&& AT->size == BT->size && AT->alignment == BT->alignment
			&& A.IsObjectHandle() == B.IsObjectHandle() && ((AT->flags & asOBJ_REF) == (BT->flags & asOBJ_REF));
	}
	bool CaptureValues(FString& Error)
	{
		for (const auto& Pair : Storage)
		{
			const auto* Global = GlobalsByKey.FindRef(Pair.Key);
			if (!Global || Global->IsNativeDeclaration() || Global->type.IsReadOnly()) continue;
			auto Value = Values.FindRef(Pair.Key);
			if (Value && !Value->Reference && !Value->Constructed) continue;
			FBackup Backup;
			Backup.Type = Global->type; Backup.Destination = Pair.Value.get();
			if (Backup.Type.IsPrimitive())
			{
				auto Copy = std::make_shared<asQWORD>(0);
				FMemory::Memcpy(Copy.get(), Backup.Destination, Backup.Type.GetSizeOfVariableBytes());
				Backup.Copy = MoveTemp(Copy);
			}
			else if (Value && Value->Reference)
			{
				void* Object = *static_cast<void**>(Backup.Destination);
				auto* Type = Value->Type;
				if (Object) Engine.AddRefScriptObject(Object, Type);
				Backup.Copy = std::shared_ptr<void>(new void*(Object), [Owner = &Engine, Type](void* Copy)
				{
					void* Saved = *static_cast<void**>(Copy);
					if (Saved) Owner->ReleaseScriptObject(Saved, Type);
					delete static_cast<void**>(Copy);
				});
			}
			else
			{
				auto* Type = Backup.Type.GetTypeInfo();
				void* Copy = Engine.CreateScriptObjectCopy(Backup.Destination, Type);
				if (!Copy)
				{
					Error = TEXT("Could not retain native global for replacement: ") + FString(UTF8_TO_TCHAR(Global->name.AddressOf()));
					return false;
				}
				Backup.Copy = std::shared_ptr<void>(Copy, [Owner = &Engine, Type](void* Saved) { Owner->ReleaseScriptObject(Saved, Type); });
			}
			std::lock_guard<std::mutex> Registry(Engine.registrationMutex);
			Backups.Add(MoveTemp(Backup));
		}
		return true;
	}
	bool RestoreObjects(FString* Error)
	{
		bool Restored = true;
		for (const auto& Backup : Backups)
		{
			if (Backup.Type.IsPrimitive()) continue;
			if (Backup.Type.GetTypeInfo()->GetFlags() & asOBJ_REF)
			{
				void*& Current = *static_cast<void**>(Backup.Destination);
				void* Saved = *static_cast<void**>(Backup.Copy.get());
				if (Saved) Engine.AddRefScriptObject(Saved, Backup.Type.GetTypeInfo());
				if (Current) Engine.ReleaseScriptObject(Current, Backup.Type.GetTypeInfo());
				Current = Saved;
			}
			else if (Engine.AssignScriptObject(Backup.Destination, Backup.Copy.get(), Backup.Type.GetTypeInfo()) < 0)
			{
				Restored = false;
				if (Error) *Error = TEXT("Could not restore a retained native global value.");
			}
		}
		return Restored;
	}
	void ReleaseBackups()
	{
		TArray<FBackup> Released;
		{
			std::lock_guard<std::mutex> Registry(Engine.registrationMutex);
			Released = MoveTemp(Backups);
		}
		// Native destructors and reference releases can re-enter the registry.
		Released.Empty();
	}
	void ReleaseBackupsAndRestorePrimitives()
	{
		TArray<FBackup> Primitives;
		{
			std::lock_guard<std::mutex> Registry(Engine.registrationMutex);
			for (const auto& Backup : Backups) if (Backup.Type.IsPrimitive()) Primitives.Add(Backup);
		}
		// Backup destructors can write script scalars too. Restore scalar bytes
		// only after all candidate and backup cleanup has completed.
		ReleaseBackups();
		for (const auto& Backup : Primitives)
			FMemory::Memcpy(Backup.Destination, Backup.Copy.get(), Backup.Type.GetSizeOfVariableBytes());
	}
	void DestroyRemovedValues()
	{
		for (const auto& Pair : Values)
		{
			auto Value = Pair.Value;
			if (Engine.scriptGlobalValues.FindRef(Pair.Key) == Value || !Value->Reference) continue;
			void*& Object = *static_cast<void**>(Value->Storage);
			void* Released = Object; Object = nullptr; Value->Retired = true;
			if (Released) Engine.ReleaseScriptObject(Released, Value->Type);
		}
		for (int32 Index = Constructed.Num() - 1; Index >= 0; --Index)
		{
			const auto Key = Constructed[Index];
			auto Value = Values.FindRef(Key);
			if (!Value || Engine.scriptGlobalValues.FindRef(Key) == Value || !Value->Constructed) continue;
			Value->Constructed = false;
			for (asUINT BehaviourIndex = 0; BehaviourIndex < Value->Type->metadataBehaviours.GetLength(); ++BehaviourIndex)
			{
				const auto& Behaviour = Value->Type->metadataBehaviours[BehaviourIndex];
				if (Behaviour.kind != asBEHAVE_DESTRUCT || !Behaviour.function) continue;
				auto* Context = static_cast<asCContext*>(Engine.CreateContext());
				if (!Context) continue;
				if (Context->Prepare(Behaviour.function) >= 0 && Context->SetObject(Value->Storage) >= 0) Context->Execute();
				Context->Release();
			}
		}
	}
};

bool asCScriptEngine::BeginDefinitionReplacement(FString& OutDiagnostic)
{
	std::lock_guard<std::recursive_mutex> Lock(globalInitializationMutex);
	OutDiagnostic.Reset();
	if (definitionReplacement || shuttingDown || vmRetirementRequested)
	{
		OutDiagnostic = TEXT("SDK replacement is busy or retiring.");
		return false;
	}
	auto State = std::make_shared<asSDefinitionReplacement>(*this);
	{
		std::lock_guard<std::mutex> Registry(registrationMutex);
		definitionReplacement = State;
	}
	if (State->CaptureValues(OutDiagnostic)) return true;
	State->ReleaseBackups();
	std::lock_guard<std::mutex> Registry(registrationMutex);
	definitionReplacement.reset();
	return false;
}

void asCScriptEngine::CommitDefinitionReplacement()
{
	std::lock_guard<std::recursive_mutex> Lock(globalInitializationMutex);
	auto State = definitionReplacement;
	if (!State) return;
	State->ReleaseBackups();
	State->DestroyRemovedValues();
	{
		std::lock_guard<std::mutex> Registry(registrationMutex);
		for (auto& Pair : scriptGlobalValues)
			if (auto* Global = globalsByKey.FindRef(Pair.Key)) Pair.Value->Type = CastToObjectType(Global->type.GetTypeInfo());
		definitionReplacement.reset();
	}
	if (!State->DeferredRetirement.IsEmpty()) RetireDefinitionSets(State->DeferredRetirement);
}

bool asCScriptEngine::RollbackDefinitionReplacement(FString* OutDiagnostic)
{
	std::lock_guard<std::recursive_mutex> Lock(globalInitializationMutex);
	if (OutDiagnostic) OutDiagnostic->Reset();
	auto State = definitionReplacement;
	if (!State) return true;
	TArray<asCDefinitions*> Added;
	for (const auto& Set : definitionSets) if (!State->Owns(Set.Get())) Added.Add(Set.Get());
	// Restore owned references first so candidate-only objects lose their roots.
	// Keep candidate metadata/code callable until their destructors have run.
	bool Restored = State->RestoreObjects(OutDiagnostic);
	TSet<asSStableKey> CandidateGlobals;
	{
		std::lock_guard<std::mutex> Registry(registrationMutex);
		for (auto* Set : Added)
			for (const auto* Global : Set->GetGlobals())
				if (globalsByKey.FindRef(Global->GetStableKey()) == Global && !State->KeepsStorage(Global->GetStableKey()))
					CandidateGlobals.Add(Global->GetStableKey());
	}
	ReleaseScriptGlobalReferences(&CandidateGlobals);
	DestroyScriptGlobalValues(&CandidateGlobals);
	GarbageCollect(asGC_FULL_CYCLE);
	if (!Added.IsEmpty()) RetireDefinitionSets(Added);
	for (asUINT Index = 0; Index < scriptModules.GetLength(); ++Index)
		if (auto* Module = scriptModules[Index]; Module && !State->HasModule(Module)) Module->Discard();
	TArray<asCExecutableSnapshot*> Removed;
	{
		std::lock_guard<std::mutex> Registry(registrationMutex);
		std::lock_guard<std::mutex> Publication(executablePublicationMutex);
		for (auto* Snapshot : publishedSnapshotLeases)
			if (!State->Snapshots.Contains(Snapshot)) { Snapshot->Engine.store(nullptr); Removed.Add(Snapshot); }
		typesByKey = State->TypesByKey; typesByName = State->TypesByName; typesById = State->TypesById;
		functionsByKey = State->FunctionsByKey; functionsById = State->FunctionsById;
		globalsByKey = State->GlobalsByKey; globalsByName = State->GlobalsByName;
		globalBindings = State->Bindings; scriptGlobalStorage = State->Storage; scriptGlobalValues = State->Values;
		scriptGlobalValueKeys = State->ValueKeys; scriptGlobalStorageLifetimes = State->Lifetimes;
		constructedScriptGlobals = State->Constructed; initializedScriptGlobals = State->Initialized;
		initializingScriptGlobals = State->Initializing; failedScriptGlobalInitializers = State->Failed;
		publishedExecutables = State->Executables; nativeInterfaces = State->Interfaces;
		definitionSets = State->Sets; admittedHostGraphs = State->HostGraphs;
		publishedSnapshotLeases = State->Snapshots; nextTypeId = State->NextType; nextFunctionId = State->NextFunction;
	}
	for (auto* Snapshot : Removed) Snapshot->Release();
	for (const auto& Entry : State->ModuleNames)
		for (asUINT Index = 0; Index < scriptModules.GetLength(); ++Index)
			if (scriptModules[Index] == Entry.Key) { Entry.Key->SetName(TCHAR_TO_UTF8(*Entry.Value)); break; }
	// A destructor may have written an already-restored native value. Restore
	// owned values again, then release backups before the final scalar copy.
	Restored = State->RestoreObjects(OutDiagnostic) && Restored;
	State->ReleaseBackupsAndRestorePrimitives();
	std::lock_guard<std::mutex> Registry(registrationMutex);
	definitionReplacement.reset();
	return Restored;
}


int asCScriptEngine::InitializeScriptGlobals(FString& OutDiagnostic)
{
 std::lock_guard<std::recursive_mutex> InitializationLock(globalInitializationMutex);
 OutDiagnostic.Reset();
 if (!BeginVmOperation()) { OutDiagnostic = TEXT("Script global initialization requires a live SDK."); return asINIT_GLOBAL_VARS_FAILED; }
 ON_SCOPE_EXIT { EndVmOperation(); };
 asIScriptContext* Context = nullptr;
 ON_SCOPE_EXIT { if (Context) Context->Release(); };
 for (const asCDefinitions* Set : GetRegisteredDefinitions())
 {
  for (const asCGlobalProperty* Global : Set->GetGlobals())
  {
   asCScriptFunction* Initializer = Set->GetGlobalInitializer(*Global);
   const asSStableKey Key = Global->GetStableKey();
   // Withdrawn generations retain metadata leases but do not own current cells.
   if (FindGlobalProperty(Key) != Global) continue;
   std::shared_ptr<asSScriptGlobalValue> Value;
   { std::lock_guard<std::mutex> Lock(registrationMutex); Value = scriptGlobalValues.FindRef(Key); }
   if ((!Initializer && !Value) || initializedScriptGlobals.Contains(Key)) continue;
   if (initializingScriptGlobals.Contains(Key) || failedScriptGlobalInitializers.Contains(Key))
   {
    OutDiagnostic = TEXT("Script global initialization is recursive or previously failed: ") + FString(UTF8_TO_TCHAR(Global->name.AddressOf()));
    return asINIT_GLOBAL_VARS_FAILED;
   }
   initializingScriptGlobals.Add(Key);
   asCGlobalProperty* const MutableGlobal = const_cast<asCGlobalProperty*>(Global);
   asCModule* const PreviousGlobalModule = MutableGlobal->module;
   if (MutableGlobal->module == nullptr)
   {
    asCModule* OwnerModule = Initializer ? Initializer->module : nullptr;
    for (asUINT ModIdx = 0; !OwnerModule && ModIdx < scriptModules.GetLength(); ++ModIdx)
    {
     if (asCModule* Mod = scriptModules[ModIdx])
     {
      for (asUINT FnIdx = 0; !OwnerModule && FnIdx < Mod->GetFunctionCount(); ++FnIdx)
      {
       auto* Fn = static_cast<asCScriptFunction*>(Mod->GetFunctionByIndex(FnIdx));
       if (Fn && Fn->GetDefinitions() == Set) { OwnerModule = Mod; }
      }
      for (asUINT TypeIdx = 0; !OwnerModule && TypeIdx < Mod->GetObjectTypeCount(); ++TypeIdx)
      {
       auto* Type = static_cast<asCTypeInfo*>(Mod->GetObjectTypeByIndex(TypeIdx));
       if (Type && Type->GetDefinitions() == Set) { OwnerModule = Mod; }
      }
      for (asUINT GlobIdx = 0; !OwnerModule && GlobIdx < Mod->scriptGlobalsList.GetLength(); ++GlobIdx)
      {
       if (Mod->scriptGlobalsList[GlobIdx] == Global) { OwnerModule = Mod; }
      }
     }
    }
    MutableGlobal->module = OwnerModule;
   }
   asCGlobalProperty* const PreviousInitializingGlobal = asCModule::InitializingGlobalProperty;
   asCModule::InitializingGlobalProperty = MutableGlobal;
   ON_SCOPE_EXIT
   {
    asCModule::InitializingGlobalProperty = PreviousInitializingGlobal;
    MutableGlobal->module = PreviousGlobalModule;
   };
   if (!Context) Context = CreateContext();
   int Executed = Context ? asEXECUTION_FINISHED : asERROR;
   if (Value && !Value->Reference && !Initializer && !Value->Constructed && Context)
   {
    asCScriptFunction* Constructor = nullptr;
    bool HasConstructors = false;
    for (asUINT Index = 0; Index < Value->Type->metadataBehaviours.GetLength(); ++Index)
    {
     const auto& Behaviour = Value->Type->metadataBehaviours[Index];
     if (Behaviour.kind != asBEHAVE_CONSTRUCT || !Behaviour.function) continue;
     HasConstructors = true;
     if (Behaviour.function->GetParamCount() == 0) Constructor = Behaviour.function;
    }
    if (Constructor)
    {
     const int Prepared = Context->Prepare(Constructor);
     const int ObjectSet = Prepared >= 0 ? Context->SetObject(Value->Storage) : Prepared;
     Executed = ObjectSet >= 0 ? Context->Execute() : ObjectSet;
    }
    else if (HasConstructors || !(Value->Type->flags & asOBJ_POD)) Executed = asNO_FUNCTION;
    if (Executed == asEXECUTION_FINISHED) RecordScriptGlobalConstruction(Value->Storage, Value->Type);
   }
   if (Executed == asEXECUTION_FINISHED && Initializer)
   {
    const int Prepared = Context->Prepare(Initializer);
    Executed = Prepared >= 0 ? Context->Execute() : Prepared;
   }
   if (Executed == asEXECUTION_FINISHED && Value && !Value->Reference && !Value->Constructed) Executed = asERROR;
   initializingScriptGlobals.Remove(Key);
   if (Executed != asEXECUTION_FINISHED)
   {
    failedScriptGlobalInitializers.Add(Key);
    OutDiagnostic = FString::Printf(TEXT("Script global initializer failed for %s: %s (state=%d)"),
     UTF8_TO_TCHAR(Global->name.AddressOf()), Context && Context->GetExceptionString() ? UTF8_TO_TCHAR(Context->GetExceptionString()) : TEXT("constructor or context unavailable"), Executed);
    return asINIT_GLOBAL_VARS_FAILED;
   }
   initializedScriptGlobals.Add(Key);
  }
 }
 return asSUCCESS;
}

void asCScriptEngine::RecordScriptGlobalConstruction(void* Storage, const asCObjectType* Type)
{
 // Ordinary local constructors do not participate in global initialization.
 // Release the registry lock before joining the global lifecycle lock.
 { std::lock_guard<std::mutex> Lock(registrationMutex); if (!scriptGlobalValueKeys.Contains(Storage)) return; }
 std::lock_guard<std::recursive_mutex> InitializationLock(globalInitializationMutex);
 if (initializingScriptGlobals.IsEmpty()) return;
 std::lock_guard<std::mutex> Lock(registrationMutex);
 const asSStableKey* Key = scriptGlobalValueKeys.Find(Storage);
 if (!Key || !initializingScriptGlobals.Contains(*Key)) return;
 auto Value = scriptGlobalValues.FindRef(*Key);
 if (!Value || Value->Reference || Value->Type != Type || Value->Constructed) return;
 Value->Constructed = true;
 constructedScriptGlobals.Add(*Key);
}

bool asCScriptEngine::CanWriteScriptGlobalReference(void* Storage, void* Object)
{
 std::lock_guard<std::mutex> Lock(registrationMutex);
 auto* Weak = scriptGlobalStorageLifetimes.Find(Storage);
 if (!Weak) return true;
 auto Value = Weak->lock();
 if (!Value) { scriptGlobalStorageLifetimes.Remove(Storage); return true; }
 return !Value->Reference || !Object || (!Value->Retired && !shuttingDown && !vmRetirementRequested);
}

void asCScriptEngine::ReleaseScriptGlobalReferences(const TSet<asSStableKey>* Keys)
{
 std::lock_guard<std::recursive_mutex> InitializationLock(globalInitializationMutex);
 TArray<TPair<std::shared_ptr<asSScriptGlobalValue>, void*>> References;
 {
  std::lock_guard<std::mutex> Lock(registrationMutex);
  for (const auto& Pair : scriptGlobalValues)
  {
   const auto& Value = Pair.Value;
   if (!Value->Reference || Value->Retired || (Keys && !Keys->Contains(Pair.Key))) continue;
   Value->Retired = true;
   void*& Object = *static_cast<void**>(Value->Storage);
   if (Object) References.Emplace(Value, Object);
   Object = nullptr;
  }
 }
 // Releasing an object can execute script destructors and query live globals.
 for (const auto& Reference : References) ReleaseScriptObject(Reference.Value, Reference.Key->Type);
}

void asCScriptEngine::VisitScriptGlobalStorage(TFunctionRef<void(const asCDataType&, void*)> Visitor)
{
 struct FGlobalStorageView
 {
  asCDataType Type;
  std::shared_ptr<void> Storage;
  std::shared_ptr<asCTypeInfo> TypeLease;
 };
 TArray<FGlobalStorageView> Values;
 {
  // GC workers must not wait on the game thread's initializer lifecycle lock.
  // Capture immutable type ownership and storage under the short registry lock.
  std::lock_guard<std::mutex> Lock(registrationMutex);
  for (const auto& Pair : scriptGlobalValues)
  {
   const auto& Value = Pair.Value;
   if (Value->Retired || (!Value->Reference && !Value->Constructed)) continue;
   const asCGlobalProperty* Global = globalsByKey.FindRef(Pair.Key);
   if (!Global) continue;
   asCTypeInfo* Info = Global->type.GetTypeInfo();
   if (Info) Info->AddRef();
   Values.Add({Global->type, std::shared_ptr<void>(Value, Value->Storage),
    std::shared_ptr<asCTypeInfo>(Info, [](asCTypeInfo* Type) { if (Type) Type->Release(); })});
  }
  if (definitionReplacement)
  {
   for (const auto& Backup : definitionReplacement->Backups)
   {
    asCTypeInfo* Info = Backup.Type.GetTypeInfo();
    if (Info) Info->AddRef();
    Values.Add({Backup.Type, Backup.Copy,
     std::shared_ptr<asCTypeInfo>(Info, [](asCTypeInfo* Type) { if (Type) Type->Release(); })});
   }
  }
 }
 for (const auto& Value : Values) Visitor(Value.Type, Value.Storage.get());
}

void asCScriptEngine::DestroyScriptGlobalValues(const TSet<asSStableKey>* Keys)
{
 std::lock_guard<std::recursive_mutex> InitializationLock(globalInitializationMutex);
 TArray<std::shared_ptr<asSScriptGlobalValue>> Values;
 {
  std::lock_guard<std::mutex> Lock(registrationMutex);
  for (int32 Index = constructedScriptGlobals.Num() - 1; Index >= 0; --Index)
  {
   const asSStableKey Key = constructedScriptGlobals[Index];
   if (Keys && !Keys->Contains(Key)) continue;
   auto Value = scriptGlobalValues.FindRef(Key);
   if (Value && Value->Constructed) { Value->Constructed = false; Values.Add(MoveTemp(Value)); }
   constructedScriptGlobals.RemoveAt(Index);
  }
 }
 for (const auto& Value : Values)
 {
  for (asUINT Index = 0; Index < Value->Type->metadataBehaviours.GetLength(); ++Index)
  {
   const auto& Behaviour = Value->Type->metadataBehaviours[Index];
   if (Behaviour.kind != asBEHAVE_DESTRUCT || !Behaviour.function) continue;
   asCContext* Context = static_cast<asCContext*>(CreateContext());
   if (Context)
   {
    if (Context->PrepareForVmCleanup(Behaviour.function) >= 0 && Context->SetObject(Value->Storage) >= 0) Context->Execute();
    Context->Release();
   }
  }
  Value->Type = nullptr;
 }
}

asERegistrationResult asCScriptEngine::RegisterExternalDefinitions(TUniquePtr<asCDefinitions> Set)
{
	const TMap<const asCTypeInfo*, int> TypeIds;
	const TMap<const asCScriptFunction*, int> FunctionIds;
	return RegisterExternalDefinitions(MoveTemp(Set), TypeIds, FunctionIds);
}

asERegistrationResult asCScriptEngine::InjectDefinitions(const asCDefinitions& Graph)
{
	std::lock_guard<std::mutex> EngineLock(registrationMutex);
	if (shuttingDown || vmRetirementRequested || registrationRetired) return asERegistrationResult::Retired;
	auto IsAdmitted = [&](const asCDefinitions* Item) -> bool
	{
		for (const asCDefinitionGraphLease& Lease : admittedHostGraphs)
		{
			if (Lease.Get() == Item) return true;
		}
		return false;
	};
	if (IsAdmitted(&Graph)) return asERegistrationResult::AlreadyRegistered;
	if (Graph.GetOptions().Kind != asETypeInfoKind::HostProcess) return asERegistrationResult::InvalidArgument;
	if (Graph.GetState() != asEDefinitionState::Frozen) return asERegistrationResult::InvalidState;
	TArray<asCDefinitions*> Closure;
	TSet<asCDefinitions*> Visited;
	std::function<asERegistrationResult(asCDefinitions*)> Visit = [&](asCDefinitions* Item) -> asERegistrationResult
	{
		if (!Item || Visited.Contains(Item)) return asERegistrationResult::Succeeded;
		Visited.Add(Item);
		if (Item->GetOptions().Kind != asETypeInfoKind::HostProcess) return asERegistrationResult::InvalidArgument;
		if (Item->GetState() != asEDefinitionState::Frozen) return asERegistrationResult::InvalidState;
		for (asCDefinitions* Dependency : Item->GetDependencies())
		{
			const asERegistrationResult Nested = Visit(Dependency);
			if (Nested != asERegistrationResult::Succeeded) return Nested;
		}
		Closure.Add(Item);
		return asERegistrationResult::Succeeded;
	};
	if (const asERegistrationResult Walk = Visit(const_cast<asCDefinitions*>(&Graph)); Walk != asERegistrationResult::Succeeded)
	{
		return Walk;
	}
	TArray<asCDefinitionGraphLease> NewLeases;
	for (asCDefinitions* Item : Closure)
	{
		if (IsAdmitted(Item)) continue;
		asCDefinitionGraphLease Lease = Item->RetainGraph();
		if (!Lease) return asERegistrationResult::InvalidState;
		NewLeases.Add(MoveTemp(Lease));
	}
	std::vector<asCDefinitions*> LockOrder;
	for (asCDefinitions* Item : Closure) LockOrder.push_back(Item);
	std::sort(LockOrder.begin(), LockOrder.end(), std::less<asCDefinitions*>{});
	std::vector<std::unique_lock<std::mutex>> SetLocks;
	for (asCDefinitions* Item : LockOrder) SetLocks.emplace_back(Item->MutationMutex);
	for (asCDefinitions* Item : Closure)
	{
		if (Item->Options.PointerByteSize != sizeof(void*) || Item->Options.TargetProfile != "native" ||
			Item->Options.FloatIsFloat64 != ep.floatIsFloat64 || !Item->ValidateFrozenLayout())
		{
			return asERegistrationResult::InvalidLayout;
		}
		if (!Item->ValidateAccessSnapshot()) return asERegistrationResult::InvalidState;
	}
	int32 AdditionalTypes = 0;
	int32 AdditionalFunctions = 0;
	int32 AdditionalGlobals = 0;
	for (asCDefinitions* Item : Closure)
	{
		if (IsAdmitted(Item)) continue;
		AdditionalTypes += Item->Types.Num();
		AdditionalFunctions += Item->Functions.Num();
		AdditionalGlobals += Item->Globals.Num();
	}
	// Stage only delta entries so injecting a template specialization or
	// additional graph does not deep-copy 60,000+ existing Host entries.
	decltype(typesByKey) DeltaTypesByKey;
	decltype(typesByName) DeltaTypesByName;
	decltype(typesById) DeltaTypesById;
	decltype(functionsByKey) DeltaFunctionsByKey;
	decltype(functionsById) DeltaFunctionsById;
	decltype(globalsByKey) DeltaGlobalsByKey;
	decltype(globalsByName) DeltaGlobalsByName;
	DeltaTypesByKey.Reserve(AdditionalTypes);
	DeltaTypesByName.Reserve(AdditionalTypes);
	DeltaTypesById.Reserve(AdditionalTypes);
	DeltaFunctionsByKey.Reserve(AdditionalFunctions);
	DeltaFunctionsById.Reserve(AdditionalFunctions);
	DeltaGlobalsByKey.Reserve(AdditionalGlobals);
	DeltaGlobalsByName.Reserve(AdditionalGlobals);
	int NextType = nextTypeId;
	int NextFunction = nextFunctionId;
	auto HasTypeKey = [&](const asSStableKey& K) { return typesByKey.Contains(K) || DeltaTypesByKey.Contains(K); };
	auto HasFuncKey = [&](const asSStableKey& K) { return functionsByKey.Contains(K) || DeltaFunctionsByKey.Contains(K); };
	auto HasGlobalKey = [&](const asSStableKey& K) { return globalsByKey.Contains(K) || DeltaGlobalsByKey.Contains(K); };
	auto HasTypeName = [&](const FString& N) { return typesByName.Contains(N) || DeltaTypesByName.Contains(N); };
	auto HasGlobalName = [&](const FString& N) { return globalsByName.Contains(N) || DeltaGlobalsByName.Contains(N); };
	auto HasTypeId = [&](int Id) { return typesById.Contains(Id) || DeltaTypesById.Contains(Id); };
	auto HasFuncId = [&](int Id) { return functionsById.Contains(Id) || DeltaFunctionsById.Contains(Id); };
	for (asCDefinitions* Item : Closure)
	{
		if (IsAdmitted(Item)) continue;
		for (asCTypeInfo* Type : Item->Types)
		{
			if (HasTypeKey(Type->GetStableKey()) || HasFuncKey(Type->GetStableKey()) || HasGlobalKey(Type->GetStableKey()))
				return asERegistrationResult::IdentityConflict;
			const FString Name = MetadataTypeName(*Type);
			const auto* Object = CastToObjectType(Type);
			const bool IsSpecialization = Object && Object->GetTemplateDefinition();
			if (!IsSpecialization && (HasTypeName(Name) || HasGlobalName(Name)))
				return asERegistrationResult::NameConflict;
			const int* Id = Item->BoundTypeIds.Find(Type);
			if (!Id || asCTypeIdAllocator::IsFixedPrimitiveTypeId(*Id) || HasTypeId(*Id))
				return asERegistrationResult::InvalidIdentity;
			const int Sequence = asCTypeIdAllocator::TypeSequenceFromTypeId(*Id) + 1;
			if (Sequence > NextType) NextType = Sequence;
			DeltaTypesByKey.Add(Type->GetStableKey(), Type);
			DeltaTypesById.Add(*Id, Type);
			if (!IsSpecialization) DeltaTypesByName.Add(Name, Type);
		}
		for (asCScriptFunction* Function : Item->Functions)
		{
			if (!Function->IsMetadataCallableSignature() &&
				(HasFuncKey(Function->GetStableKey()) || HasTypeKey(Function->GetStableKey()) || HasGlobalKey(Function->GetStableKey())))
			{
				return asERegistrationResult::IdentityConflict;
			}
			const int* Id = Item->BoundFunctionIds.Find(Function);
			if (!Id || *Id <= 0 || HasFuncId(*Id)) return asERegistrationResult::InvalidIdentity;
			if (*Id + 1 > NextFunction && *Id != MAX_int32) NextFunction = *Id + 1;
			if (!Function->IsMetadataCallableSignature()) DeltaFunctionsByKey.Add(Function->GetStableKey(), Function);
			DeltaFunctionsById.Add(*Id, Function);
		}
		for (asCGlobalProperty* Global : Item->Globals)
		{
			const auto& GlobalKey = Global->GetStableKey();
			if (HasGlobalKey(GlobalKey) || HasTypeKey(GlobalKey) || HasFuncKey(GlobalKey))
				return asERegistrationResult::IdentityConflict;
			const FString Name = MetadataName(Global->nameSpace->name.AddressOf(), Global->name.AddressOf());
			if (HasGlobalName(Name) || HasTypeName(Name)) return asERegistrationResult::NameConflict;
			DeltaGlobalsByKey.Add(GlobalKey, Global);
			DeltaGlobalsByName.Add(Name, Global);
		}
	}
	typesByKey.Reserve(typesByKey.Num() + DeltaTypesByKey.Num());
	typesByName.Reserve(typesByName.Num() + DeltaTypesByName.Num());
	typesById.Reserve(typesById.Num() + DeltaTypesById.Num());
	functionsByKey.Reserve(functionsByKey.Num() + DeltaFunctionsByKey.Num());
	functionsById.Reserve(functionsById.Num() + DeltaFunctionsById.Num());
	globalsByKey.Reserve(globalsByKey.Num() + DeltaGlobalsByKey.Num());
	globalsByName.Reserve(globalsByName.Num() + DeltaGlobalsByName.Num());
	typesByKey.Append(MoveTemp(DeltaTypesByKey));
	typesByName.Append(MoveTemp(DeltaTypesByName));
	typesById.Append(MoveTemp(DeltaTypesById));
	functionsByKey.Append(MoveTemp(DeltaFunctionsByKey));
	functionsById.Append(MoveTemp(DeltaFunctionsById));
	globalsByKey.Append(MoveTemp(DeltaGlobalsByKey));
	globalsByName.Append(MoveTemp(DeltaGlobalsByName));
	nextTypeId = NextType;
	nextFunctionId = NextFunction;
	for (asCDefinitionGraphLease& Lease : NewLeases)
	{
		admittedHostGraphs.Add(MoveTemp(Lease));
	}
	return asERegistrationResult::Succeeded;
}

asERegistrationResult asCScriptEngine::RegisterExternalDefinitions(
	TUniquePtr<asCDefinitions> Set,
	const TMap<const asCTypeInfo*, int>& PublishedTypeIds,
	const TMap<const asCScriptFunction*, int>& PublishedFunctionIds)
{
	return RegisterExternalDefinitions(MoveTemp(Set), PublishedTypeIds, PublishedFunctionIds, {});
}

asERegistrationResult asCScriptEngine::RegisterExternalDefinitions(
	TUniquePtr<asCDefinitions> Set,
	const TMap<const asCTypeInfo*, int>& PublishedTypeIds,
	const TMap<const asCScriptFunction*, int>& PublishedFunctionIds,
	const TMap<asSStableKey, std::shared_ptr<void>>& OwnedGlobalStorage)
{
	if (!Set) return asERegistrationResult::InvalidArgument;
	asCDefinitions* const Root = Set.Get();
	if (!OwnedGlobalStorage.IsEmpty() && !Root->IsFrozen()) return asERegistrationResult::InvalidState;
	for (const auto& Binding : OwnedGlobalStorage)
	{
		const asCGlobalProperty* Global = Root->FindGlobalProperty(Binding.Key);
		if (!Binding.Value || !Global) return asERegistrationResult::InvalidArgument;
		// A supplied native cell is already constructed and must not also have a script initializer.
		if (Global->HasScriptStorage() && !Global->type.IsPrimitive() &&
			(!Global->type.IsReadOnly() || Root->GetGlobalInitializer(*Global)))
			return asERegistrationResult::InvalidLayout;
	}
	std::lock_guard<std::mutex> EngineLock(registrationMutex);
	if (shuttingDown || vmRetirementRequested || registrationRetired) return asERegistrationResult::Retired;
	if (!Root->IsFrozen()) return asERegistrationResult::InvalidState;
	TArray<asCDefinitions*> Closure;
	TSet<asCDefinitions*> Visited;
	std::function<void(asCDefinitions*)> Visit = [&](asCDefinitions* Item)
	{
		if (!Item || Visited.Contains(Item)) return;
		Visited.Add(Item);
		for (asCDefinitions* Dependency : Item->GetDependencies()) Visit(Dependency);
		Closure.Add(Item);
	};
	Visit(Root);
	auto IsAdmitted = [&](const asCDefinitions* Ptr) -> bool
	{
		for (const asCDefinitionGraphLease& Lease : admittedHostGraphs)
		{
			if (Lease.Get() == Ptr) return true;
		}
		return false;
	};
	auto IsAdopted = [&](asCDefinitions* Ptr) -> bool
	{
		if (Ptr == Root) return true;
		if (IsAdmitted(Ptr)) return true;
		for (const asCDefinitionGraphLease& Owned : definitionSets)
			if (Owned.Get() == Ptr) return true;
		return false;
	};
	for (asCDefinitions* Item : Closure)
	{
		if (!IsAdopted(Item)) return asERegistrationResult::InvalidState;
	}
	// Every Engine acquires images in this order, so overlapping dependency DAGs
	// cannot form a lock cycle across two competing Engine registration calls.
	std::vector<asCDefinitions*> LockOrder;
	for (asCDefinitions* Item : Closure) LockOrder.push_back(Item);
	std::sort(LockOrder.begin(), LockOrder.end(), std::less<asCDefinitions*>{});
	std::vector<std::unique_lock<std::mutex>> SetLocks;
	for (auto* Item : LockOrder) SetLocks.emplace_back(Item->MutationMutex);
	auto EngineFromSet = [&](asCDefinitions* Item) -> asCScriptEngine*
	{
		for (const asCDefinitionGraphLease& Owned : definitionSets)
			if (Owned.Get() == Item) return this;
		for (asCTypeInfo* Type : Item->Types)
		{
			if (Type && Type->engine) return Type->engine;
		}
		for (asCScriptFunction* Function : Item->Functions)
		{
			if (Function && Function->engine) return Function->engine;
		}
		return nullptr;
	};
	if (Root->GetState() == asEDefinitionState::Retired) return asERegistrationResult::Retired;
	if (asCScriptEngine* Existing = EngineFromSet(Root))
	{
		return Existing == this ? asERegistrationResult::AlreadyRegistered : asERegistrationResult::ForeignEngine;
	}
	for (asCDefinitions* Item : Closure)
	{
		if (IsAdmitted(Item)) continue;
		if (Item->GetState() == asEDefinitionState::Retired) return asERegistrationResult::Retired;
		if (asCScriptEngine* Existing = EngineFromSet(Item))
		{
			if (Existing != this) return asERegistrationResult::ForeignEngine;
		}
		if (Item->GetState() != asEDefinitionState::Frozen && Item->GetState() != asEDefinitionState::Attached)
			return asERegistrationResult::InvalidState;
		if (Item->Options.PointerByteSize != sizeof(void*) || Item->Options.TargetProfile != "native" ||
			Item->Options.FloatIsFloat64 != ep.floatIsFloat64 || !Item->ValidateFrozenLayout())
			return asERegistrationResult::InvalidLayout;
		if (!Item->ValidateFrozenIdentity()) return asERegistrationResult::InvalidIdentity;
		if (!Item->ValidateAccessSnapshot()) return asERegistrationResult::InvalidState;
	}

	// Stage only delta entries without touching any visible Engine or Set state.
	// Failure leaves the prior snapshot intact without copying 60,000+ Host entries per module.
	int32 AdditionalTypes = 0;
	int32 AdditionalFunctions = 0;
	int32 AdditionalGlobals = 0;
	for (asCDefinitions* Item : Closure)
	{
		if (IsAdmitted(Item) || EngineFromSet(Item) == this) continue;
		AdditionalTypes += Item->Types.Num();
		AdditionalFunctions += Item->Functions.Num();
		AdditionalGlobals += Item->Globals.Num();
	}
	decltype(typesByKey) DeltaTypesByKey;
	decltype(typesByName) DeltaTypesByName;
	decltype(typesById) DeltaTypesById;
	decltype(functionsByKey) DeltaFunctionsByKey;
	decltype(functionsById) DeltaFunctionsById;
	decltype(globalsByKey) DeltaGlobalsByKey;
	decltype(globalsByName) DeltaGlobalsByName;
	TMap<asSStableKey, void*> DeltaGlobalBindings;
	DeltaTypesByKey.Reserve(AdditionalTypes);
	DeltaTypesByName.Reserve(AdditionalTypes);
	DeltaTypesById.Reserve(AdditionalTypes);
	DeltaFunctionsByKey.Reserve(AdditionalFunctions);
	DeltaFunctionsById.Reserve(AdditionalFunctions);
	DeltaGlobalsByKey.Reserve(AdditionalGlobals);
	DeltaGlobalsByName.Reserve(AdditionalGlobals);
	DeltaGlobalBindings.Reserve(AdditionalGlobals);
	int NextType = nextTypeId;
	int NextFunction = nextFunctionId;
	auto HasTypeKey = [&](const asSStableKey& K) { return typesByKey.Contains(K) || DeltaTypesByKey.Contains(K); };
	auto HasFuncKey = [&](const asSStableKey& K) { return functionsByKey.Contains(K) || DeltaFunctionsByKey.Contains(K); };
	auto HasGlobalKey = [&](const asSStableKey& K) { return globalsByKey.Contains(K) || DeltaGlobalsByKey.Contains(K); };
	auto HasTypeName = [&](const FString& N) { return typesByName.Contains(N) || DeltaTypesByName.Contains(N); };
	auto HasGlobalName = [&](const FString& N) { return globalsByName.Contains(N) || DeltaGlobalsByName.Contains(N); };
	auto HasTypeId = [&](int Id) { return typesById.Contains(Id) || DeltaTypesById.Contains(Id); };
	auto HasFuncId = [&](int Id) { return functionsById.Contains(Id) || DeltaFunctionsById.Contains(Id); };
	TMap<asSStableKey, std::shared_ptr<void>> NewScriptStorage;
	TMap<asSStableKey, std::shared_ptr<asSScriptGlobalValue>> NewScriptValues;
	TSet<asSStableKey> ReusedInitialized;
	asUINT UnpublishedTypes = 0;
	asUINT UnpublishedFunctions = 0;
	for (asCDefinitions* Item : Closure)
	{
		if (IsAdmitted(Item) || EngineFromSet(Item) == this) continue;
		for (asCTypeInfo* Type : Item->Types)
		{
			if (!PublishedTypeIds.Find(Type)) ++UnpublishedTypes;
		}
		for (asCScriptFunction* Function : Item->Functions)
		{
			if (!PublishedFunctionIds.Find(Function)) ++UnpublishedFunctions;
		}
	}
	asSTypeIdReservation Unpublished;
	if (UnpublishedTypes > 0 || UnpublishedFunctions > 0)
	{
		asSTypeIdReservationRequest Request;
		Request.TypeSequenceCount = UnpublishedTypes;
		Request.FunctionIdCount = UnpublishedFunctions;
		if (asCTypeIdRegistry::Get().Reserve(Request, Unpublished) != asTYPE_ID_RESERVE_SUCCEEDED)
		{
			return asERegistrationResult::InvalidState;
		}
	}
	int NextReservedType = Unpublished.FirstTypeSequence;
	int NextReservedFunction = Unpublished.FirstFunctionId;
	TMap<const asCTypeInfo*, int> NewOwnedTypeIds;
	TMap<const asCScriptFunction*, int> NewOwnedFunctionIds;
	NewOwnedTypeIds.Reserve(AdditionalTypes);
	NewOwnedFunctionIds.Reserve(AdditionalFunctions);
	for (asCDefinitions* Item : Closure)
	{
		if (IsAdmitted(Item) || EngineFromSet(Item) == this)
		{
			continue;
		}
		for (asCTypeInfo* Type : Item->Types)
		{
			if (HasTypeKey(Type->GetStableKey()) || HasFuncKey(Type->GetStableKey()) || HasGlobalKey(Type->GetStableKey()))
				return asERegistrationResult::IdentityConflict;
			const FString Name = MetadataTypeName(*Type);
			const auto* Object = CastToObjectType(Type);
			const bool IsSpecialization = Object && Object->GetTemplateDefinition();
			if (!IsSpecialization && (HasTypeName(Name) || HasGlobalName(Name))) return asERegistrationResult::NameConflict;
			int Id = 0;
			if (const int* Published = PublishedTypeIds.Find(Type))
			{
				Id = *Published;
				if (asCTypeIdAllocator::IsFixedPrimitiveTypeId(Id) || HasTypeId(Id))
					return asERegistrationResult::InvalidIdentity;
				const int Sequence = asCTypeIdAllocator::TypeSequenceFromTypeId(Id) + 1;
				if (Sequence > NextType) NextType = Sequence;
			}
			else if (definitionReplacement
				&& !Type->GetStableKey().IsZero()
				&& definitionReplacement->ReplacedTypeIds.Contains(Type->GetStableKey())
				&& !HasTypeId(definitionReplacement->ReplacedTypeIds[Type->GetStableKey()]))
			{
				Id = definitionReplacement->ReplacedTypeIds[Type->GetStableKey()];
				const int Sequence = asCTypeIdAllocator::TypeSequenceFromTypeId(Id) + 1;
				if (Sequence > NextType) NextType = Sequence;
			}
			else
			{
				Id = asCTypeIdAllocator::EncodeObjectTypeId(NextReservedType++, Type->flags);
				const int Sequence = asCTypeIdAllocator::TypeSequenceFromTypeId(Id) + 1;
				if (Sequence > NextType) NextType = Sequence;
			}
			DeltaTypesByKey.Add(Type->GetStableKey(), Type); DeltaTypesById.Add(Id, Type);
			// Specializations share the authored template name. Their complete
			// identity, not an invented display string, selects the actual object.
			if (!IsSpecialization) DeltaTypesByName.Add(Name, Type);
			NewOwnedTypeIds.Add(Type, Id);
		}
		for (asCScriptFunction* Function : Item->Functions)
		{
			if (!Function->IsMetadataCallableSignature() &&
				(HasFuncKey(Function->GetStableKey()) || HasTypeKey(Function->GetStableKey()) || HasGlobalKey(Function->GetStableKey())))
				return asERegistrationResult::IdentityConflict;
			int Id = 0;
			if (const int* Published = PublishedFunctionIds.Find(Function))
			{
				Id = *Published;
				if (Id <= 0 || HasFuncId(Id)) return asERegistrationResult::InvalidIdentity;
				if (Id + 1 > NextFunction && Id != MAX_int32) NextFunction = Id + 1;
			}
			else if (definitionReplacement
				&& !Function->IsMetadataCallableSignature()
				&& !Function->GetStableKey().IsZero()
				&& definitionReplacement->ReplacedFunctionIds.Contains(Function->GetStableKey())
				&& !HasFuncId(definitionReplacement->ReplacedFunctionIds[Function->GetStableKey()]))
			{
				Id = definitionReplacement->ReplacedFunctionIds[Function->GetStableKey()];
				if (Id + 1 > NextFunction && Id != MAX_int32) NextFunction = Id + 1;
			}
			else
			{
				Id = NextReservedFunction++;
				if (Id + 1 > NextFunction && Id != MAX_int32) NextFunction = Id + 1;
			}
			if (!Function->IsMetadataCallableSignature()) DeltaFunctionsByKey.Add(Function->GetStableKey(), Function);
			DeltaFunctionsById.Add(Id, Function);
			NewOwnedFunctionIds.Add(Function, Id);
		}
		for (asCGlobalProperty* Global : Item->Globals)
		{
			const auto& Key = Global->GetStableKey();
			if (HasGlobalKey(Key) || HasTypeKey(Key) || HasFuncKey(Key))
				return asERegistrationResult::IdentityConflict;
			const FString Name = MetadataName(Global->nameSpace->name.AddressOf(), Global->name.AddressOf());
			if (HasGlobalName(Name) || HasTypeName(Name)) return asERegistrationResult::NameConflict;
			DeltaGlobalsByKey.Add(Key, Global); DeltaGlobalsByName.Add(Name, Global);
			if (const auto* SuppliedStorage = OwnedGlobalStorage.Find(Key))
			{
				DeltaGlobalBindings.Add(Key, SuppliedStorage->get());
				NewScriptStorage.Add(Key, *SuppliedStorage);
			}
			else if (Item->Options.Kind == asETypeInfoKind::ScriptEngine && Global->HasScriptStorage())
			{
				std::shared_ptr<void> Storage;
				const auto* Previous=definitionReplacement?definitionReplacement->GlobalsByKey.FindRef(Key):nullptr;
				// A new generation initializes its own immutable native values.
				if(Previous&&!Global->type.IsReadOnly()&&!Previous->type.IsReadOnly()
					&&asSDefinitionReplacement::Compatible(Previous->type,Global->type)&&definitionReplacement->Storage.Contains(Key))
				{
					Storage=definitionReplacement->Storage.FindRef(Key);
					if(auto Value=definitionReplacement->Values.FindRef(Key))NewScriptValues.Add(Key,Value);
					if(definitionReplacement->Initialized.Contains(Key))ReusedInitialized.Add(Key);
				}
				else if (Global->type.IsPrimitive())
				{
					if (Global->type.GetSizeOfVariableBytes() > 8) return asERegistrationResult::InvalidLayout;
					Storage = std::make_shared<asQWORD>(0);
				}
				else
				{
					asCObjectType* Type = CastToObjectType(Global->type.GetTypeInfo());
					if (!Type || (Type->flags & asOBJ_CALLABLE_TYPE)) return asERegistrationResult::InvalidLayout;
					const bool Reference = (Type->flags & asOBJ_REF) != 0;
					if (!Reference && (!(Type->flags & asOBJ_VALUE) || (Type->flags & asOBJ_SCRIPT_OBJECT)
						|| Global->type.IsObjectHandle() || Type->size <= 0 || Type->alignment <= 0)) return asERegistrationResult::InvalidLayout;
					auto Value = std::make_shared<asSScriptGlobalValue>(Type, Reference);
					if (!Value->Storage) return asERegistrationResult::InvalidState;
					Storage = std::shared_ptr<void>(Value, Value->Storage);
					NewScriptValues.Add(Key, MoveTemp(Value));
				}
				DeltaGlobalBindings.Add(Key, Storage.get());
				NewScriptStorage.Add(Key, MoveTemp(Storage));
			}
		}
	}
	for (asCDefinitions* Item : Closure)
	{
		if (IsAdmitted(Item) || EngineFromSet(Item) == this) continue;
		Item->State.store(asEDefinitionState::Attaching, std::memory_order_release);
		for (asCTypeInfo* Type : Item->Types)
		{
			if (!Type) continue;
			if (const int* Id = NewOwnedTypeIds.Find(Type)) Item->BoundTypeIds.Add(Type, *Id);
			Type->engine = this;
		}
		for (asCScriptFunction* Function : Item->Functions)
		{
			if (!Function) continue;
			if (const int* Id = NewOwnedFunctionIds.Find(Function)) Item->BoundFunctionIds.Add(Function, *Id);
			Function->engine = this;
		}
	}
	{
		std::lock_guard<std::mutex> PublicationLock(executablePublicationMutex);
		for (asCDefinitions* Item : Closure)
			if (!IsAdmitted(Item))
				for (asCScriptFunction* Function : Item->Functions)
					if (Function && Function->funcType == asFUNC_SYSTEM)
						if (auto Interface = Function->GetProcessInterface()) nativeInterfaces.Add(Function->GetStableKey(), MoveTemp(Interface));
	}
	definitionSets.Add(asCDefinitions::AdoptGraph(MoveTemp(Set)));
	typesByKey.Append(MoveTemp(DeltaTypesByKey)); typesByName.Append(MoveTemp(DeltaTypesByName)); typesById.Append(MoveTemp(DeltaTypesById));
	functionsByKey.Append(MoveTemp(DeltaFunctionsByKey)); functionsById.Append(MoveTemp(DeltaFunctionsById));
	globalsByKey.Append(MoveTemp(DeltaGlobalsByKey)); globalsByName.Append(MoveTemp(DeltaGlobalsByName));
	globalBindings.Append(MoveTemp(DeltaGlobalBindings));
	initializedScriptGlobals.Append(ReusedInitialized);
	for (auto& Pair : NewScriptStorage) scriptGlobalStorage.Add(Pair.Key, MoveTemp(Pair.Value));
	for (auto& Pair : NewScriptValues)
	{
		scriptGlobalValueKeys.Add(Pair.Value->Storage, Pair.Key);
		if (Pair.Value->Reference) scriptGlobalStorageLifetimes.Add(Pair.Value->Storage, Pair.Value);
		if(Pair.Value->Constructed)constructedScriptGlobals.AddUnique(Pair.Key);
		scriptGlobalValues.Add(Pair.Key, MoveTemp(Pair.Value));
	}
	nextTypeId = NextType; nextFunctionId = NextFunction;
	for (asCDefinitions* Item : Closure)
	{
		if (IsAdmitted(Item)) continue;
		Item->State.store(asEDefinitionState::Attached, std::memory_order_release);
	}
	// Engine queries take EngineLock; image binding queries take their image
	// lock. Neither can see IDs or visibility from a partially committed graph.
	return asERegistrationResult::Succeeded;
}

void asCScriptEngine::UnpublishDefinitionSets(TConstArrayView<asCDefinitions*> Sets)
{
	std::lock_guard<std::recursive_mutex> InitializationLock(globalInitializationMutex);
	if (!BeginVmOperation(true)) return;
	ON_SCOPE_EXIT { EndVmOperation(); };
	TSet<asSStableKey> RetiringGlobals;
	{
		std::lock_guard<std::mutex> Lock(registrationMutex);
		for (const auto& Owned : definitionSets)
			if (Sets.Contains(Owned.Get()))
				for (const asCGlobalProperty* Global : Owned->GetGlobals())
					if (globalsByKey.FindRef(Global->GetStableKey()) == Global) RetiringGlobals.Add(Global->GetStableKey());
	}
	TSet<asSStableKey> DestroyingGlobals=RetiringGlobals;
	{
		std::lock_guard<std::mutex> Registry(registrationMutex);
		if (definitionReplacement)
			for (const auto& Key : RetiringGlobals)
				if (definitionReplacement->KeepsStorage(Key)) DestroyingGlobals.Remove(Key);
	}
	ReleaseScriptGlobalReferences(&DestroyingGlobals);
	DestroyScriptGlobalValues(&DestroyingGlobals);
	TArray<asSStableKey> ExecutableKeys;
	{
		std::lock_guard<std::mutex> EngineLock(registrationMutex);
		TSet<asCDefinitions*> Owned;
		for (const asCDefinitionGraphLease& Item : definitionSets)
		{
			Owned.Add(Item.Get());
		}
		for (asCDefinitions* Set : Sets)
		{
			if (!Set || !Owned.Contains(Set))
			{
				continue;
			}
			for (asCTypeInfo* Type : Set->Types)
			{
				if (!Type)
				{
					continue;
				}
				// Stable identities are reused by replacement generations. Only the
				// exact declaration being withdrawn owns the current lookup entry.
				if (typesByKey.FindRef(Type->GetStableKey()) == Type) typesByKey.Remove(Type->GetStableKey());
				const FString Name = MetadataTypeName(*Type);
				if (typesByName.FindRef(Name) == Type) typesByName.Remove(Name);
				if (const int* Id = Set->BoundTypeIds.Find(Type); Id && typesById.FindRef(*Id) == Type)
				{
					if (definitionReplacement && !Type->GetStableKey().IsZero())
					{
						definitionReplacement->ReplacedTypeIds.Add(Type->GetStableKey(), *Id);
					}
					typesById.Remove(*Id);
				}
			}
			for (asCScriptFunction* Function : Set->Functions)
			{
				if (!Function)
				{
					continue;
				}
				if (!Function->IsMetadataCallableSignature() && functionsByKey.FindRef(Function->GetStableKey()) == Function)
				{
					functionsByKey.Remove(Function->GetStableKey());
					ExecutableKeys.Add(Function->GetStableKey());
				}
				if (const int* Id = Set->BoundFunctionIds.Find(Function); Id && functionsById.FindRef(*Id) == Function)
				{
					if (definitionReplacement && !Function->IsMetadataCallableSignature() && !Function->GetStableKey().IsZero())
					{
						definitionReplacement->ReplacedFunctionIds.Add(Function->GetStableKey(), *Id);
					}
					functionsById.Remove(*Id);
				}
			}
			for (asCGlobalProperty* Global : Set->Globals)
			{
				if (!Global)
				{
					continue;
				}
				if (globalsByKey.FindRef(Global->GetStableKey()) != Global) continue;
				globalsByKey.Remove(Global->GetStableKey());
				initializedScriptGlobals.Remove(Global->GetStableKey());
				initializingScriptGlobals.Remove(Global->GetStableKey());
				failedScriptGlobalInitializers.Remove(Global->GetStableKey());
				if (auto Value = scriptGlobalValues.FindRef(Global->GetStableKey())) scriptGlobalValueKeys.Remove(Value->Storage);
				constructedScriptGlobals.Remove(Global->GetStableKey());
				scriptGlobalValues.Remove(Global->GetStableKey());
				if (scriptGlobalStorage.Remove(Global->GetStableKey()) > 0) globalBindings.Remove(Global->GetStableKey());
				if (Global->nameSpace)
				{
					globalsByName.Remove(MetadataName(Global->nameSpace->name.AddressOf(), Global->name.AddressOf()));
				}
			}
		}
	}
	for (const asSStableKey& Key : ExecutableKeys)
	{
		if (asCExecutableFunction* Existing = FindPublishedExecutable(Key))
		{
			UnpublishExecutable(Key, Existing);
		}
	}
}

void asCScriptEngine::RetireDefinitionSets(TConstArrayView<asCDefinitions*> Sets)
{
	std::lock_guard<std::recursive_mutex> InitializationLock(globalInitializationMutex);
	if (definitionReplacement)
	{
		TArray<asCDefinitions*> Immediate;
		for (auto* Set : Sets)
			if (definitionReplacement->Owns(Set)) definitionReplacement->DeferredRetirement.AddUnique(Set);
			else Immediate.Add(Set);
		if (Immediate.Num() != Sets.Num())
		{
			if (!Immediate.IsEmpty()) RetireDefinitionSets(Immediate);
			return;
		}
	}
	if (!BeginVmOperation(true)) return;
	ON_SCOPE_EXIT { EndVmOperation(); };
	UnpublishDefinitionSets(Sets);
	TArray<asCDefinitionGraphLease> ReleasedSets;
	{
		std::lock_guard<std::mutex> EngineLock(registrationMutex);
		TSet<asCDefinitions*> Retire;
		for (asCDefinitions* Set : Sets)
		{
			if (Set)
			{
				Retire.Add(Set);
			}
		}
		for (asUINT ModuleIndex = 0; ModuleIndex < scriptModules.GetLength(); ++ModuleIndex)
		{
			if (asCModule* Module = scriptModules[ModuleIndex])
			{
				bool bOwnsRetired = false;
				auto MarksRetired = [&](asITypeInfo* Info) -> bool
				{
					asCTypeInfo* Type = static_cast<asCTypeInfo*>(Info);
					return Type && Retire.Contains(Type->GetDefinitions());
				};
				for (asUINT TypeIndex = 0; !bOwnsRetired && TypeIndex < Module->GetObjectTypeCount(); ++TypeIndex)
				{
					bOwnsRetired = MarksRetired(Module->GetObjectTypeByIndex(TypeIndex));
				}
				for (asUINT EnumIndex = 0; !bOwnsRetired && EnumIndex < Module->GetEnumCount(); ++EnumIndex)
				{
					bOwnsRetired = MarksRetired(Module->GetEnumByIndex(EnumIndex));
				}
				for (asUINT FunctionIndex = 0; !bOwnsRetired && FunctionIndex < Module->GetFunctionCount(); ++FunctionIndex)
				{
					auto* Function = static_cast<asCScriptFunction*>(Module->GetFunctionByIndex(FunctionIndex));
					bOwnsRetired = Function && Retire.Contains(Function->GetDefinitions());
				}
				if (bOwnsRetired)
				{
					Module->DetachDefinitionOwnedTypes();
				}
			}
		}
		for (int32 Index = definitionSets.Num() - 1; Index >= 0; --Index)
		{
			asCDefinitions* Item = definitionSets[Index].Get();
			if (!Retire.Contains(Item))
			{
				continue;
			}
			Item->BoundEngine = nullptr;
			for (asCTypeInfo* Type : Item->Types)
			{
				if (Type)
				{
					Type->engine = nullptr;
				}
			}
			for (asCScriptFunction* Function : Item->Functions)
			{
				if (Function)
				{
					Function->engine = nullptr;
				}
			}
			Item->BoundTypeIds.Empty();
			Item->BoundFunctionIds.Empty();
			Item->State.store(asEDefinitionState::Retired, std::memory_order_release);
			ReleasedSets.Add(MoveTemp(definitionSets[Index]));
			definitionSets.RemoveAt(Index);
		}
	}
	asSJITFunctionBinding EmptyBinding;
	for (const asCDefinitionGraphLease& Released : ReleasedSets)
	{
		if (const asCDefinitions* Item = Released.Get())
		{
			for (asCScriptFunction* Function : Item->GetFunctions())
			{
				if (Function)
				{
					Function->SetJITBinding(EmptyBinding);
				}
			}
		}
	}
	ReleasedSets.Empty();
}

void asCScriptEngine::RetireExternalDefinitions()
{
	if(definitionReplacement)RollbackDefinitionReplacement();
	std::lock_guard<std::recursive_mutex> InitializationLock(globalInitializationMutex);
	{
		std::lock_guard<std::mutex> EngineLock(registrationMutex);
		std::lock_guard<std::mutex> PublishLock(executablePublicationMutex);
		if (registrationRetired) return;
		if (!vmRetirementRequested.exchange(true)) ++executablePublicationGeneration;
		if (vmOperations || vmDrainActive) return;
		vmDrainActive = true;
	}
	// Global references can be the final owners of objects that retain this SDK.
	ReleaseScriptGlobalReferences();
	{
		std::lock_guard<std::mutex> Lock(executablePublicationMutex);
		if (vmObjectLeases || vmOperations) { vmDrainActive = false; return; }
	}
	// Native destructors may query metadata or enter cleanup contexts. Keep all
	// indexes callable and invoke them outside registration/publication locks.
	DestroyScriptGlobalValues();
	{ std::lock_guard<std::mutex> Lock(executablePublicationMutex); vmDrainActive = false; }
	TArray<asCDefinitionGraphLease> ReleasedSets;
	TArray<asCDefinitionGraphLease> ReleasedHosts;
	{
		std::lock_guard<std::mutex> EngineLock(registrationMutex);
		if (registrationRetired) return;
		std::unique_lock<std::mutex> PublishLock(executablePublicationMutex);
		if (!vmRetirementRequested.exchange(true)) ++executablePublicationGeneration;
		if (vmObjectLeases || vmOperations || vmDrainActive) return;
		std::vector<asCDefinitions*> LockOrder;
		for (const asCDefinitionGraphLease& Item : definitionSets) LockOrder.push_back(Item.Get());
		std::sort(LockOrder.begin(), LockOrder.end(), std::less<asCDefinitions*>{});
		std::vector<std::unique_lock<std::mutex>> SetLocks;
		for (auto* Item : LockOrder) SetLocks.emplace_back(Item->MutationMutex);
		typesByKey.Empty(); typesByName.Empty(); typesById.Empty();
		functionsByKey.Empty(); functionsById.Empty();
		globalsByKey.Empty(); globalsByName.Empty();
		globalBindings.Empty();
		scriptGlobalStorageLifetimes.Empty();
		scriptGlobalValueKeys.Empty();
		scriptGlobalValues.Empty();
		scriptGlobalStorage.Empty();
		constructedScriptGlobals.Empty();
		initializedScriptGlobals.Empty();
		initializingScriptGlobals.Empty();
		failedScriptGlobalInitializers.Empty();
		defaultArrayObjectType = nullptr;
		stringFactory = nullptr;
		stringType = asCDataType();
		TArray<asCExecutableSnapshot*> SnapshotLeases;
		{

			++executablePublicationGeneration;
			publishedExecutables.Empty();
			SnapshotLeases = MoveTemp(publishedSnapshotLeases);
			// Caller-held snapshots can outlive the Engine. Their immutable code
			// remains readable, but destruction must not call a dead publisher.
			for (asCExecutableSnapshot* Snapshot : SnapshotLeases)
				if (Snapshot) Snapshot->Engine.store(nullptr);
			// Current native generations remain Engine-owned cleanup leases until final
			// drain/destruction; retired admissions cannot install or execute new work.
			registrationRetired = true;
		}
		PublishLock.unlock();
		for (asCExecutableSnapshot* Snapshot : SnapshotLeases)
		{
			if (Snapshot) Snapshot->Release();
		}
		for (const auto& Item : definitionSets)
		{
			Item->BoundEngine = nullptr;
			for (asCTypeInfo* Type : Item->Types)
			{
				if (Type) Type->engine = nullptr;
			}
			for (asCScriptFunction* Function : Item->Functions)
			{
				if (Function) Function->engine = nullptr;
			}
			Item->BoundTypeIds.Empty(); Item->BoundFunctionIds.Empty();
			Item->State.store(asEDefinitionState::Retired, std::memory_order_release);
		}
		for (asUINT ModuleIndex = 0; ModuleIndex < scriptModules.GetLength(); ++ModuleIndex)
		{
			if (asCModule* Module = scriptModules[ModuleIndex])
			{
				Module->DetachDefinitionOwnedTypes();
			}
		}
		registrationRetired = true;
		ReleasedSets = MoveTemp(definitionSets);
		ReleasedHosts = MoveTemp(admittedHostGraphs);
	}
	// Clear JIT bindings on every detached definition-owned function outside
	// lock domains so providers/coordinators release CodeLeases even if an
	// external lease keeps the definition graph alive past Engine retirement.
	asSJITFunctionBinding EmptyBinding;
	for (const asCDefinitionGraphLease& Released : ReleasedSets)
	{
		if (const asCDefinitions* Item = Released.Get())
		{
			for (asCScriptFunction* Function : Item->GetFunctions())
			{
				if (Function)
				{
					Function->SetJITBinding(EmptyBinding);
				}
			}
		}
	}
	// Final image destruction can execute container destructors. Release outside
	// both lock domains, after all Engine pointers and visible bindings are gone.
	ReleasedSets.Empty();
	ReleasedHosts.Empty();
}

asCTypeInfo* asCScriptEngine::FindType(const char* Namespace, const char* Name) const
{
	if (!Namespace || !Name) return nullptr;
	std::lock_guard<std::mutex> Lock(registrationMutex);
	return typesByName.FindRef(MetadataName(Namespace, Name));
}

asCObjectType* asCScriptEngine::FindTemplateInstance(const asCObjectType* Template, TConstArrayView<asCDataType> Arguments) const
{
	if (!Template) return nullptr;
	std::lock_guard<std::mutex> Lock(registrationMutex);
	for (const asCDefinitionGraphLease& Lease : admittedHostGraphs)
	{
		if (asCDefinitions* Graph = Lease.Get())
		{
			if (asCObjectType* Found = Graph->FindTemplateInstance(Template, Arguments)) return Found;
		}
	}
	if (liveDefinitions)
	{
		if (asCObjectType* Found = liveDefinitions->FindTemplateInstance(Template, Arguments)) return Found;
	}
	return nullptr;
}

asERegistrationResult asCScriptEngine::SpecializeTemplate(asCObjectType& Template, TConstArrayView<asCDataType> Arguments, asCObjectType*& Out)
{
	std::lock_guard<std::mutex> Lock(registrationMutex);
	Out = nullptr;
	bool bPrivate = false;
	for (const asCDataType& Argument : Arguments)
	{
		if (asCTypeInfo* Type = Argument.GetTypeInfo())
		{
			if (Type->GetTypeInfoKind() != asETypeInfoKind::HostProcess) bPrivate = true;
		}
	}
	if (!bPrivate)
	{
		for (const asCDefinitionGraphLease& Lease : admittedHostGraphs)
		{
			if (asCDefinitions* Graph = Lease.Get())
			{
				if (asCObjectType* Found = Graph->FindTemplateInstance(&Template, Arguments))
				{
					Out = Found;
					return asERegistrationResult::Succeeded;
				}
			}
		}
		return asERegistrationResult::InvalidArgument;
	}
	for (const asCDataType& Argument : Arguments)
	{
		if (asCTypeInfo* Type = Argument.GetTypeInfo())
		{
			if (Type->GetTypeInfoKind() == asETypeInfoKind::HostProcess) continue;
			if (Type->GetEngine() != this) return asERegistrationResult::ForeignEngine;
		}
	}
	asCDefinitions* Live = EnsureLiveDefinitions();
	if (!Live) return asERegistrationResult::InvalidState;
	if (asCDefinitions* Host = Template.GetDefinitions())
	{
		if (Live->AddDependency(Host) != asEDefinitionResult::Succeeded) return asERegistrationResult::InvalidArgument;
	}
	if (asCObjectType* Existing = Live->FindTemplateInstance(&Template, Arguments))
	{
		Out = Existing;
		return asERegistrationResult::AlreadyRegistered;
	}
	FString ArgumentIdentity;
	for (const asCDataType& Argument : Arguments)
	{
		if (asCTypeInfo* Type = Argument.GetTypeInfo())
		{
			ArgumentIdentity += TEXT("|");
			ArgumentIdentity += UTF8_TO_TCHAR(Type->GetNamespace());
			ArgumentIdentity += TEXT("::");
			ArgumentIdentity += UTF8_TO_TCHAR(Type->GetName());
		}
		else
		{
			ArgumentIdentity += FString::Printf(TEXT("|tok%d"), static_cast<int32>(Argument.GetTokenType()));
		}
	}
	const FString InstanceName = FString(UTF8_TO_TCHAR(Template.GetName())) + ArgumentIdentity;
	const asSStableKey Key = MakeLiveStableKey("tmpl", Template.GetNamespace(), TCHAR_TO_UTF8(*InstanceName));
	if (Live->CreateHostTemplateInstance(Template, Key, Arguments, Out) != asEDefinitionResult::Succeeded || !Out)
	{
		Out = nullptr;
		return asERegistrationResult::InvalidArgument;
	}
	if (PublishLiveType(*Out) < 0)
	{
		Out = nullptr;
		return asERegistrationResult::InvalidIdentity;
	}
	return asERegistrationResult::Succeeded;
}

asCTypeInfo* asCScriptEngine::FindType(const asSStableKey& Key) const
{
	std::lock_guard<std::mutex> Lock(registrationMutex);
	return typesByKey.FindRef(Key);
}

asCScriptFunction* asCScriptEngine::FindFunction(const asSStableKey& Key) const
{
	std::lock_guard<std::mutex> Lock(registrationMutex);
	return functionsByKey.FindRef(Key);
}

asCScriptFunction* asCScriptEngine::FindRegisteredFunction(const asSStableKey& Key) const
{
	std::lock_guard<std::mutex> Lock(registrationMutex);
	if (asCScriptFunction* Function = functionsByKey.FindRef(Key))
	{
		return Function;
	}
	for (const TPair<int, asCScriptFunction*>& Pair : functionsById)
	{
		if (Pair.Value && Pair.Value->GetStableKey() == Key)
		{
			return Pair.Value;
		}
	}
	return nullptr;
}

asCGlobalProperty* asCScriptEngine::FindGlobalProperty(const char* Namespace, const char* Name) const
{
	if (!Namespace || !Name) return nullptr;
	std::lock_guard<std::mutex> Lock(registrationMutex);
	return globalsByName.FindRef(MetadataName(Namespace, Name));
}

asCGlobalProperty* asCScriptEngine::FindGlobalProperty(const asSStableKey& Key) const
{
	std::lock_guard<std::mutex> Lock(registrationMutex);
	return globalsByKey.FindRef(Key);
}

void* asCScriptEngine::FindGlobalBindingAddress(const asSStableKey& Key) const
{
	std::lock_guard<std::mutex> Lock(registrationMutex);
	return globalBindings.FindRef(Key);
}

TArray<TPair<asCGlobalProperty*, void*>> asCScriptEngine::GetScriptGlobalProperties() const
{
	std::lock_guard<std::mutex> Lock(registrationMutex);
	TArray<TPair<asCGlobalProperty*, void*>> Result;
	for (const TPair<asSStableKey, asCGlobalProperty*>& Pair : globalsByKey)
	{
		asCGlobalProperty* Prop = Pair.Value;
		if (Prop != nullptr && Prop->HasScriptStorage())
		{
			void* Addr = Prop->GetAddressOfValue();
			if (Addr == nullptr)
			{
				Addr = globalBindings.FindRef(Pair.Key);
			}
			Result.Emplace(Prop, Addr);
		}
	}
	return Result;
}

TPair<asUINT, asUINT> asCScriptEngine::GetRegistrationCounts() const
{
	std::lock_guard<std::mutex> Lock(registrationMutex);
	return {static_cast<asUINT>(typesByKey.Num()), static_cast<asUINT>(functionsById.Num())};
}

TArray<const asCDefinitions*> asCScriptEngine::GetRegisteredDefinitions() const
{
	std::lock_guard<std::mutex> Lock(registrationMutex);
	TArray<const asCDefinitions*> Result;
	Result.Reserve(definitionSets.Num() + admittedHostGraphs.Num());
	for (const asCDefinitionGraphLease& Set : definitionSets) Result.Add(Set.Get());
	for (const asCDefinitionGraphLease& Lease : admittedHostGraphs) Result.Add(Lease.Get());
	return Result;
}

void asCScriptEngine::InitializeDefinitionBuiltins()
{
auto Context = MakeShared<asCTypeContext, ESPMode::ThreadSafe>();
	auto& Registry = Context->GetIdentityRegistry();
	TUniquePtr<asCDefinitions> Set = asCDefinitions::Create();
	asEDefinitionResult Result = Set->SetIdentityContext(Context);
	asASSERT(Result == asEDefinitionResult::Succeeded);
	asSNominalTypeDescriptor TypeDescriptor;
	TypeDescriptor.StableScope = TEXT("angelscript.builtin");
	TypeDescriptor.Kind = asETypeDeclKind::Class;
	asCObjectType* Object = nullptr;
	asCObjectType* Function = nullptr;
	asSStableKey ObjectKey, FunctionKey;
	TypeDescriptor.Name = TEXT("$obj");
	auto IdentityResult = Registry.InternNominalType(TypeDescriptor, ObjectKey);
	asASSERT(IdentityResult == asETypeIdentityStatus::Succeeded);
	Result = Set->CreateObjectType(ObjectKey, "$obj", "", asOBJ_REF | asOBJ_SCRIPT_OBJECT | asOBJ_NOCOUNT, Object);
	asASSERT(Result == asEDefinitionResult::Succeeded);
	TypeDescriptor.Name = TEXT("$func");
	IdentityResult = Registry.InternNominalType(TypeDescriptor, FunctionKey);
	asASSERT(IdentityResult == asETypeIdentityStatus::Succeeded);
	Result = Set->CreateObjectType(FunctionKey, "$func", "", asOBJ_REF | asOBJ_SCRIPT_OBJECT | asOBJ_NOCOUNT, Function);
	asASSERT(Result == asEDefinitionResult::Succeeded);
	asSStableKey VoidKey;
	IdentityResult = Context->InternPrimitiveTypeUse(asEPrimitiveType::Void, VoidKey);
	asASSERT(IdentityResult == asETypeIdentityStatus::Succeeded);
	// Typed declaration only. Runtime construction, GC and delegate invocation
	// remain dormant; there are no parser strings or registered native callables.
	asSFunctionIdentityDescriptor Method;
	Method.StableScope = TypeDescriptor.StableScope;
	Method.Owner = ObjectKey;
	Method.Kind = asEFunctionIdentityKind::Constructor;
	Method.Name = TEXT("$obj");
	Method.ReturnType = VoidKey;
	asSStableKey MethodKey;
	IdentityResult = Registry.InternFunction(Method, MethodKey);
	asASSERT(IdentityResult == asETypeIdentityStatus::Succeeded);
	asCScriptFunction* Declaration = nullptr;
	Result = Set->CreateFunction(MethodKey, "$obj", "", asFUNC_SYSTEM, Declaration);
	asASSERT(Result == asEDefinitionResult::Succeeded);
	Result = Set->DefineFunction(*Declaration, Set->Primitive(ttVoid), {}, Object);
	asASSERT(Result == asEDefinitionResult::Succeeded);
	Result = Set->SetFunctionDeclarationFacts(*Declaration, asEFunctionIdentityKind::Constructor, Object);
	asASSERT(Result == asEDefinitionResult::Succeeded);
	Result = Set->AddBehaviour(*Object, asBEHAVE_CONSTRUCT, *Declaration);
	asASSERT(Result == asEDefinitionResult::Succeeded);
	Result = Set->FinalizeLayouts(); asASSERT(Result == asEDefinitionResult::Succeeded);
	Result = Set->Freeze(); asASSERT(Result == asEDefinitionResult::Succeeded);
	const auto Registration = RegisterExternalDefinitions(MoveTemp(Set));
	asASSERT(Registration == asERegistrationResult::Succeeded);
	if (Registration != asERegistrationResult::Succeeded) configFailed = true;
	UNUSED_VAR(Result); UNUSED_VAR(IdentityResult);
}

asUINT asCScriptEngine::CountTypes(asQWORD Include, asQWORD Exclude) const
{
	std::lock_guard<std::mutex> Lock(registrationMutex);
	asUINT Count = 0;
	auto CountSet = [&](const asCDefinitions* Set)
	{
		if (!Set) return;
		for (asCTypeInfo* Type : Set->GetTypes())
			if (Type && (Type->flags & Include) && !(Type->flags & Exclude)) ++Count;
	};
	for (const auto& Set : definitionSets) CountSet(Set.Get());
	CountSet(liveDefinitions.Get());
	return Count;
}

asCTypeInfo* asCScriptEngine::TypeByIndex(asUINT Index, asQWORD Include, asQWORD Exclude) const
{
	std::lock_guard<std::mutex> Lock(registrationMutex);
	auto Visit = [&](const asCDefinitions* Set) -> asCTypeInfo*
	{
		if (!Set) return nullptr;
		for (asCTypeInfo* Type : Set->GetTypes())
		{
			if (!Type || !(Type->flags & Include) || (Type->flags & Exclude)) continue;
			if (Index == 0) return Type;
			--Index;
		}
		return nullptr;
	};
	if (asCTypeInfo* Type = Visit(liveDefinitions.Get())) return Type;
	for (const auto& Set : definitionSets)
		if (asCTypeInfo* Type = Visit(Set.Get())) return Type;
	return nullptr;
}

END_AS_NAMESPACE
