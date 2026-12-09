#include "Binds/AngelscriptModuleBindingABI.h"

#include "AngelscriptBinds.h"
#include "AngelscriptDebugValue.h"
#include "AngelscriptEngine.h"
#include "AngelscriptType.h"

#include "HAL/PlatformProcess.h"
#include "Modules/ModuleManager.h"
#include "UObject/UObjectIterator.h"
#include "UObject/UnrealType.h"

#if PLATFORM_WINDOWS
#include "Windows/AllowWindowsPlatformTypes.h"
#include <Windows.h>
#include "Windows/HideWindowsPlatformTypes.h"
#elif PLATFORM_UNIX || PLATFORM_MAC
#include <dlfcn.h>
#endif

#include "StartAngelscriptHeaders.h"
#include "as_definitions.h"
#include "EndAngelscriptHeaders.h"

#include <atomic>
#include <mutex>

DEFINE_LOG_CATEGORY_STATIC(LogAngelscriptModuleBindings, Log, All);

#if IS_MONOLITHIC
extern "C" void Angelscript_RegisterAllGeneratedMonolithicModuleBindings_Stub() {}
#if defined(_MSC_VER)
#pragma comment(linker, "/alternatename:Angelscript_RegisterAllGeneratedMonolithicModuleBindings=Angelscript_RegisterAllGeneratedMonolithicModuleBindings_Stub")
#elif defined(__GNUC__) || defined(__clang__)
extern "C" void Angelscript_RegisterAllGeneratedMonolithicModuleBindings() __attribute__((weak, alias("Angelscript_RegisterAllGeneratedMonolithicModuleBindings_Stub")));
#endif
#endif

namespace AngelscriptModuleBindingsPrivate
{
	using namespace AngelscriptBindingABI;

	static std::atomic<bool> GHasLoadedModuleBindings{ false };
	static std::atomic<bool> GHasRefreshedModuleBindings{ false };

	// Meyer's singletons eliminate static initialization order fiasco (SIOF) across TUs
	static FCriticalSection& GetRegistryLock()
	{
		static FCriticalSection Lock;
		return Lock;
	}

	static TArray<const FModuleBindingTable*>& GetMonolithicTablesStorage()
	{
		static TArray<const FModuleBindingTable*> Tables;
		return Tables;
	}

	static TArray<const FModuleBindingTable*>& GetTestTablesStorage()
	{
		static TArray<const FModuleBindingTable*> Tables;
		return Tables;
	}

	static TArray<const FModuleBindingTable*>& GetCachedDiscoveredTablesStorage()
	{
		static TArray<const FModuleBindingTable*> Tables;
		return Tables;
	}

	static bool& GetModulesChangedSubscribedFlag()
	{
		static bool bSubscribed = false;
		return bSubscribed;
	}

	static bool IsValidTable(const FModuleBindingTable* Table)
	{
		if (Table == nullptr)
		{
			return false;
		}
		if (Table->Magic != TableMagic || Table->Version != AbiVersion)
		{
			return false;
		}
		if (Table->TableSize < sizeof(FModuleBindingTable))
		{
			return false;
		}
		if (Table->StringPool == nullptr
			|| Table->StringPoolSize == 0u
			|| Table->ModuleNameOffset >= Table->StringPoolSize
			|| Table->StringPool[Table->StringPoolSize - 1u] != '\0')
		{
			return false;
		}
#if !WITH_EDITOR
		if ((Table->TableFlags & ETableFlags::EditorOnly) != 0u)
		{
			return false;
		}
#endif
		return true;
	}

	static const char* SafePoolStr(const FModuleBindingTable* Table, uint32 Offset)
	{
		if (Table == nullptr || Table->StringPool == nullptr || Offset >= Table->StringPoolSize)
		{
			return "";
		}
		return Table->StringPool + Offset;
	}

	static bool TableHasAnyBindings(const FModuleBindingTable* Table)
	{
		return Table != nullptr
			&& (Table->StructCount > 0u || Table->ClassFieldCount > 0u || Table->FuncCount > 0u || Table->GlobalVarCount > 0u);
	}

	static FString ExtractPropertyNameFromDecl(const char* Decl)
	{
		if (Decl == nullptr || Decl[0] == '\0')
		{
			return FString();
		}
		const FString DeclStr = UTF8_TO_TCHAR(Decl);
		int32 SpaceIdx = INDEX_NONE;
		if (DeclStr.FindLastChar(TEXT(' '), SpaceIdx) && SpaceIdx + 1 < DeclStr.Len())
		{
			return DeclStr.Mid(SpaceIdx + 1).TrimStartAndEnd();
		}
		return DeclStr.TrimStartAndEnd();
	}

	static FString ExtractPropertyTypeFromDecl(const char* Decl)
	{
		if (Decl == nullptr || Decl[0] == '\0')
		{
			return FString();
		}
		FString DeclStr = UTF8_TO_TCHAR(Decl);
		int32 SpaceIdx = INDEX_NONE;
		if (!DeclStr.FindLastChar(TEXT(' '), SpaceIdx) || SpaceIdx <= 0)
		{
			return FString();
		}
		FString TypePart = DeclStr.Left(SpaceIdx).TrimStartAndEnd();
		TypePart.RemoveFromStart(TEXT("const "));
		return TypePart.TrimStartAndEnd();
	}

	static asSFuncPtr MakeAsFuncPtr(FTypeErasedFuncPtr Fn)
	{
		asSFuncPtr Ptr;
		FMemory::Memzero(&Ptr, sizeof(Ptr));
		Ptr.ptr.f.func = Fn;
		Ptr.flag = 2;
		return Ptr;
	}

	static ASAutoCaller::FunctionCaller MakeAsCaller(FModuleBindingCallerFn CallerFn, uint16 ParamCount)
	{
		ASAutoCaller::FunctionCaller Caller = ASAutoCaller::FunctionCaller::Make(CallerFn);
		Caller.ParameterCount = static_cast<int>(ParamCount);
		return Caller;
	}

	static void AddTableUnique(
		const FModuleBindingTable* Table,
		TArray<const FModuleBindingTable*>& OutTables,
		TSet<const FModuleBindingTable*>& SeenPtrs,
		TSet<FString>& SeenModules)
	{
		if (!IsValidTable(Table) || SeenPtrs.Contains(Table))
		{
			return;
		}
		const FString ModName = UTF8_TO_TCHAR(SafePoolStr(Table, Table->ModuleNameOffset));
		if (ModName.IsEmpty() || SeenModules.Contains(ModName))
		{
			return;
		}
		SeenPtrs.Add(Table);
		SeenModules.Add(ModName);
		OutTables.Add(Table);
	}

	static void ProbeLoadedModuleExport(
		const FString& ModuleName,
		const FString& ModuleFilePath,
		TArray<const FModuleBindingTable*>& OutTables,
		TSet<const FModuleBindingTable*>& SeenPtrs,
		TSet<FString>& SeenModules)
	{
		if (ModuleName.IsEmpty() || ModuleFilePath.IsEmpty() || SeenModules.Contains(ModuleName))
		{
			return;
		}
		const FString ExportName = FString::Printf(TEXT("Angelscript_GetModuleBinding_%s"), *ModuleName);
		void* Symbol = nullptr;

#if PLATFORM_WINDOWS
		// Read-only probe via GetModuleHandleW avoids LoadLibrary/FreeLibrary refcount churn on active UE modules
		HMODULE ModuleHandle = ::GetModuleHandleW(*ModuleFilePath);
		if (ModuleHandle == nullptr)
		{
			ModuleHandle = ::GetModuleHandleW(*FPaths::GetCleanFilename(ModuleFilePath));
		}
		if (ModuleHandle != nullptr)
		{
			const FTCHARToUTF8 ExportUtf8(*ExportName);
			Symbol = reinterpret_cast<void*>(::GetProcAddress(ModuleHandle, ExportUtf8.Get()));
		}
#elif PLATFORM_UNIX || PLATFORM_MAC
		const FTCHARToUTF8 ExportUtf8(*ExportName);
		Symbol = ::dlsym(RTLD_DEFAULT, ExportUtf8.Get());
#else
		void* DllHandle = FPlatformProcess::GetDllHandle(*ModuleFilePath);
		if (DllHandle != nullptr)
		{
			Symbol = FPlatformProcess::GetDllExport(DllHandle, *ExportName);
			FPlatformProcess::FreeDllHandle(DllHandle);
		}
#endif

		if (Symbol == nullptr)
		{
			return;
		}
		FGetModuleBindingTableFn Getter = reinterpret_cast<FGetModuleBindingTableFn>(Symbol);
		const FModuleBindingTable* Table = Getter();
		AddTableUnique(Table, OutTables, SeenPtrs, SeenModules);
	}

	static void RecomputeHasLoadedFlagLocked(const TArray<const FModuleBindingTable*>& Tables)
	{
		bool bAnyLoaded = false;
		for (const FModuleBindingTable* Table : Tables)
		{
			if (TableHasAnyBindings(Table))
			{
				bAnyLoaded = true;
				break;
			}
		}
		GHasLoadedModuleBindings.store(bAnyLoaded, std::memory_order_release);
	}

	static void EnsureModulesChangedListener()
	{
		{
			FScopeLock Lock(&GetRegistryLock());
			if (GetModulesChangedSubscribedFlag())
			{
				return;
			}
			GetModulesChangedSubscribedFlag() = true;
		}
		FModuleManager::Get().OnModulesChanged().AddLambda([](FName ModuleName, EModuleChangeReason Reason)
		{
			if (Reason == EModuleChangeReason::ModuleUnloaded)
			{
				bool bRemoved = false;
				const FString ModNameStr = ModuleName.ToString();
				{
					FScopeLock Lock(&GetRegistryLock());
					auto& Cached = GetCachedDiscoveredTablesStorage();
					const int32 PrevCount = Cached.Num();
					Cached.RemoveAll([&ModNameStr](const FModuleBindingTable* Existing)
					{
						if (Existing == nullptr)
						{
							return true;
						}
						const FString ExistingName = UTF8_TO_TCHAR(SafePoolStr(Existing, Existing->ModuleNameOffset));
						return ExistingName.Equals(ModNameStr, ESearchCase::IgnoreCase);
					});
					bRemoved = (Cached.Num() != PrevCount);
					if (bRemoved)
					{
						RecomputeHasLoadedFlagLocked(Cached);
					}
				}
				if (bRemoved)
				{
					FAngelscriptBind::InvalidateSharedDefinitionsCollection();
					UE_LOG(LogAngelscriptModuleBindings, Log, TEXT("Removed unloaded module binding table for '%s'"), *ModNameStr);
				}
				return;
			}

			if (Reason != EModuleChangeReason::ModuleLoaded)
			{
				return;
			}
			FModuleStatus Status;
			if (!FModuleManager::Get().QueryModule(ModuleName, Status) || !Status.bIsLoaded || Status.FilePath.IsEmpty())
			{
				return;
			}

			bool bAdded = false;
			uint32 StructCount = 0u, FuncCount = 0u, FieldCount = 0u, GlobalVarCount = 0u;
			{
				FScopeLock Lock(&GetRegistryLock());
				auto& Cached = GetCachedDiscoveredTablesStorage();
				TSet<const FModuleBindingTable*> SeenPtrs;
				TSet<FString> SeenModules;
				for (const FModuleBindingTable* Existing : Cached)
				{
					SeenPtrs.Add(Existing);
					SeenModules.Add(UTF8_TO_TCHAR(SafePoolStr(Existing, Existing->ModuleNameOffset)));
				}
				const int32 PrevCount = Cached.Num();
				ProbeLoadedModuleExport(Status.Name, Status.FilePath, Cached, SeenPtrs, SeenModules);
				if (Cached.Num() > PrevCount)
				{
					bAdded = true;
					const FModuleBindingTable* NewlyLoaded = Cached.Last();
					StructCount = NewlyLoaded->StructCount;
					FuncCount = NewlyLoaded->FuncCount;
					FieldCount = NewlyLoaded->ClassFieldCount;
					GlobalVarCount = NewlyLoaded->GlobalVarCount;
					RecomputeHasLoadedFlagLocked(Cached);
				}
			}
			// Release GetRegistryLock() before invalidating shared definitions to prevent lock-order inversion
			if (bAdded)
			{
				FAngelscriptBind::InvalidateSharedDefinitionsCollection();
				UE_LOG(LogAngelscriptModuleBindings, Log,
					TEXT("Discovered late-loaded module binding table for '%s' (structs=%u funcs=%u fields=%u globals=%u)"),
					*Status.Name, StructCount, FuncCount, FieldCount, GlobalVarCount);
			}
		});
	}

	static TArray<const FModuleBindingTable*> RefreshDiscoveredTables()
	{
		EnsureModulesChangedListener();

#if IS_MONOLITHIC
		// Direct hard reference prevents /OPT:REF stripping and avoids static-init order fiasco (SIOF)
		static std::once_flag MonolithicCollectedOnce;
		std::call_once(MonolithicCollectedOnce, []()
		{
			Angelscript_RegisterAllGeneratedMonolithicModuleBindings();
		});
#endif

		FScopeLock Lock(&GetRegistryLock());
		TArray<const FModuleBindingTable*> Discovered;
		TSet<const FModuleBindingTable*> SeenPtrs;
		TSet<FString> SeenModules;

		// 1. Test tables (registered explicitly in unit tests)
		for (const FModuleBindingTable* Table : GetTestTablesStorage())
		{
			AddTableUnique(Table, Discovered, SeenPtrs, SeenModules);
		}

		// 2. Monolithic static registry tables (from AS_Binding_MonolithicRegistry.gen.cpp)
		for (const FModuleBindingTable* Table : GetMonolithicTablesStorage())
		{
			AddTableUnique(Table, Discovered, SeenPtrs, SeenModules);
		}

		// 3. Dynamically loaded module DLLs / shared objects
#if !IS_MONOLITHIC
		TArray<FModuleStatus> ModuleStatuses;
		FModuleManager::Get().QueryModules(ModuleStatuses);
		for (const FModuleStatus& Status : ModuleStatuses)
		{
			if (!Status.bIsLoaded || Status.FilePath.IsEmpty())
			{
				continue;
			}
			ProbeLoadedModuleExport(Status.Name, Status.FilePath, Discovered, SeenPtrs, SeenModules);
		}
#endif

		GetCachedDiscoveredTablesStorage() = Discovered;
		RecomputeHasLoadedFlagLocked(Discovered);
		GHasRefreshedModuleBindings.store(true, std::memory_order_release);
		return Discovered;
	}

	static TArray<const FModuleBindingTable*> GetCachedDiscoveredTables()
	{
		FScopeLock Lock(&GetRegistryLock());
		return GetCachedDiscoveredTablesStorage();
	}

	/** Table-driven FAngelscriptType backed by Hot FStructRuntimeOps + Cold FStructBindMeta */
	struct FModuleBindingStructType final : public FAngelscriptType
	{
		const FModuleBindingTable* Table = nullptr;
		uint32 StructIndex = 0u;
		FString TypeName;

		FModuleBindingStructType(const FModuleBindingTable* InTable, uint32 InStructIndex)
			: Table(InTable)
			, StructIndex(InStructIndex)
		{
			const FStructBindMeta& Meta = Table->StructMeta[StructIndex];
			TypeName = UTF8_TO_TCHAR(SafePoolStr(Table, Meta.NameOffset));
		}

		const FStructRuntimeOps& GetOps() const
		{
			return Table->StructOps[StructIndex];
		}

		const FStructBindMeta& GetMeta() const
		{
			return Table->StructMeta[StructIndex];
		}

		FString GetAngelscriptTypeName() const override
		{
			return TypeName;
		}

		UStruct* GetUnrealStruct(const FAngelscriptTypeUsage& Usage) const override
		{
			(void)Usage;
			const FStructRuntimeOps& Ops = GetOps();
			if ((Ops.Flags & AngelscriptBindingABI::EStructFlags::StructIsUnrealStruct) != 0u && Ops.GetUnrealStruct != nullptr)
			{
				return Ops.GetUnrealStruct();
			}
			return nullptr;
		}

		bool IsUnrealStruct() const override
		{
			const FStructRuntimeOps& Ops = GetOps();
			return (Ops.Flags & AngelscriptBindingABI::EStructFlags::StructIsUnrealStruct) != 0u
				&& Ops.GetUnrealStruct != nullptr
				&& Ops.GetUnrealStruct() != nullptr;
		}

		bool CanCreateProperty(const FAngelscriptTypeUsage& Usage) const override
		{
			return GetUnrealStruct(Usage) != nullptr;
		}

		FProperty* CreateProperty(const FAngelscriptTypeUsage& Usage, const FPropertyParams& Params) const override
		{
			UScriptStruct* ScriptStruct = Cast<UScriptStruct>(GetUnrealStruct(Usage));
			if (ScriptStruct == nullptr)
			{
				return nullptr;
			}
			auto* StructProp = new FStructProperty(Params.Outer, Params.PropertyName);
			StructProp->Struct = ScriptStruct;
			return StructProp;
		}

		bool MatchesProperty(const FAngelscriptTypeUsage& Usage, const FProperty* Property, EPropertyMatchType MatchType) const override
		{
			(void)MatchType;
			UStruct* Struct = GetUnrealStruct(Usage);
			if (Struct == nullptr)
			{
				return false;
			}
			const FStructProperty* StructProp = CastField<FStructProperty>(Property);
			return StructProp != nullptr && StructProp->Struct == Struct;
		}

		bool CanCopy(const FAngelscriptTypeUsage& Usage) const override
		{
			(void)Usage;
			const FStructRuntimeOps& Ops = GetOps();
			return (Ops.Flags & AngelscriptBindingABI::EStructFlags::StructPOD) != 0u || Ops.Assign != nullptr || Ops.CopyConstruct != nullptr;
		}

		bool NeedCopy(const FAngelscriptTypeUsage& Usage) const override
		{
			(void)Usage;
			return (GetOps().Flags & AngelscriptBindingABI::EStructFlags::StructPOD) == 0u;
		}

		void CopyValue(const FAngelscriptTypeUsage& Usage, void* SourcePtr, void* DestinationPtr) const override
		{
			(void)Usage;
			const FStructRuntimeOps& Ops = GetOps();
			if ((Ops.Flags & AngelscriptBindingABI::EStructFlags::StructPOD) != 0u)
			{
				FMemory::Memcpy(DestinationPtr, SourcePtr, Ops.SizeBytes);
			}
			else if (Ops.Assign != nullptr)
			{
				Ops.Assign(DestinationPtr, SourcePtr);
			}
			else if (Ops.CopyConstruct != nullptr)
			{
				if (Ops.Destruct != nullptr)
				{
					Ops.Destruct(DestinationPtr);
				}
				Ops.CopyConstruct(DestinationPtr, SourcePtr);
			}
		}

		bool CanConstruct(const FAngelscriptTypeUsage& Usage) const override
		{
			(void)Usage;
			return GetOps().Construct != nullptr;
		}

		bool NeedConstruct(const FAngelscriptTypeUsage& Usage) const override
		{
			(void)Usage;
			return GetOps().Construct != nullptr && (GetOps().Flags & AngelscriptBindingABI::EStructFlags::StructPOD) == 0u;
		}

		void ConstructValue(const FAngelscriptTypeUsage& Usage, void* DestinationPtr) const override
		{
			(void)Usage;
			const FStructRuntimeOps& Ops = GetOps();
			if (Ops.Construct != nullptr)
			{
				Ops.Construct(DestinationPtr);
			}
			else if (Ops.SizeBytes > 0u)
			{
				FMemory::Memzero(DestinationPtr, Ops.SizeBytes);
			}
		}

		bool CanDestruct(const FAngelscriptTypeUsage& Usage) const override
		{
			(void)Usage;
			return true;
		}

		bool NeedDestruct(const FAngelscriptTypeUsage& Usage) const override
		{
			(void)Usage;
			return GetOps().Destruct != nullptr;
		}

		void DestructValue(const FAngelscriptTypeUsage& Usage, void* DestinationPtr) const override
		{
			(void)Usage;
			if (GetOps().Destruct != nullptr)
			{
				GetOps().Destruct(DestinationPtr);
			}
		}

		bool CanCompare(const FAngelscriptTypeUsage& Usage) const override
		{
			(void)Usage;
			return GetOps().Equals != nullptr;
		}

		bool IsValueEqual(const FAngelscriptTypeUsage& Usage, void* SourcePtr, void* DestinationPtr) const override
		{
			(void)Usage;
			return GetOps().Equals != nullptr && GetOps().Equals(SourcePtr, DestinationPtr);
		}

		bool CanHashValue(const FAngelscriptTypeUsage& Usage) const override
		{
			(void)Usage;
			return GetOps().GetTypeHash != nullptr;
		}

		uint32 GetHash(const FAngelscriptTypeUsage& Usage, const void* Address) const override
		{
			(void)Usage;
			return GetOps().GetTypeHash != nullptr ? GetOps().GetTypeHash(Address) : 0u;
		}

		int32 GetValueSize(const FAngelscriptTypeUsage& Usage) const override
		{
			(void)Usage;
			return static_cast<int32>(GetOps().SizeBytes);
		}

		int32 GetValueAlignment(const FAngelscriptTypeUsage& Usage) const override
		{
			(void)Usage;
			return static_cast<int32>(FMath::Max<uint32>(1u, GetOps().AlignBytes));
		}

		bool GetDebuggerValue(const FAngelscriptTypeUsage& Usage, void* Address, struct FDebuggerValue& Value) const override
		{
			Value.Name = TypeName;
			Value.Type = Usage.GetAngelscriptDeclaration();
			Value.Value = TEXT("{}");
			Value.Usage = Usage;
			Value.Address = Address;
			Value.bHasMembers = GetMeta().FieldCount > 0u || GetUnrealStruct(Usage) != nullptr;
			return true;
		}

		bool GetDebuggerScope(const FAngelscriptTypeUsage& Usage, void* Address, struct FDebuggerScope& Scope) const override
		{
			if (Address == nullptr)
			{
				return false;
			}
			bool bHasMembers = false;
			const FStructBindMeta& Meta = GetMeta();
			if (Table->ClassFields != nullptr && Meta.FieldCount > 0u)
			{
				uint8* BaseBytes = static_cast<uint8*>(Address);
				const uint32 EndIdx = FMath::Min(Meta.FieldOffset + Meta.FieldCount, Table->ClassFieldCount);
				for (uint32 i = Meta.FieldOffset; i < EndIdx; ++i)
				{
					const FFieldMeta& Field = Table->ClassFields[i];
					const char* Decl = SafePoolStr(Table, Field.DeclOffset);
					const FString FieldName = ExtractPropertyNameFromDecl(Decl);
					const FString FieldTypeName = ExtractPropertyTypeFromDecl(Decl);
					TSharedPtr<FAngelscriptType> FieldType = FAngelscriptType::GetByAngelscriptTypeName(FieldTypeName);
					if (!FieldType.IsValid())
					{
						continue;
					}
					FAngelscriptTypeUsage FieldUsage(FieldType);
					FDebuggerValue DbgValue;
					if (FieldUsage.GetDebuggerValue(BaseBytes + Field.OffsetBytes, DbgValue))
					{
						DbgValue.Name = FieldName;
						Scope.Values.Add(MoveTemp(DbgValue));
						bHasMembers = true;
					}
				}
			}
			if (!bHasMembers)
			{
				if (UStruct* Struct = GetUnrealStruct(Usage))
				{
					for (TFieldIterator<FProperty> It(Struct); It; ++It)
					{
						FProperty* Property = *It;
						if (Property->ArrayDim != 1)
						{
							continue;
						}
						FAngelscriptTypeUsage PropUsage = FAngelscriptTypeUsage::FromProperty(Property);
						if (!PropUsage.IsValid())
						{
							continue;
						}
						FDebuggerValue DbgValue;
						if (PropUsage.GetDebuggerValue(Property->ContainerPtrToValuePtr<void>(Address), DbgValue, Property))
						{
							DbgValue.Name = Property->GetName();
							Scope.Values.Add(MoveTemp(DbgValue));
							bHasMembers = true;
						}
					}
				}
			}
			return bHasMembers;
		}

		bool GetDebuggerMember(const FAngelscriptTypeUsage& Usage, void* Address, const FString& Member, struct FDebuggerValue& Value) const override
		{
			if (Address == nullptr || Member.IsEmpty())
			{
				return false;
			}
			const FStructBindMeta& Meta = GetMeta();
			if (Table->ClassFields != nullptr && Meta.FieldCount > 0u)
			{
				uint8* BaseBytes = static_cast<uint8*>(Address);
				const uint32 EndIdx = FMath::Min(Meta.FieldOffset + Meta.FieldCount, Table->ClassFieldCount);
				for (uint32 i = Meta.FieldOffset; i < EndIdx; ++i)
				{
					const FFieldMeta& Field = Table->ClassFields[i];
					const char* Decl = SafePoolStr(Table, Field.DeclOffset);
					const FString FieldName = ExtractPropertyNameFromDecl(Decl);
					if (FieldName != Member)
					{
						continue;
					}
					const FString FieldTypeName = ExtractPropertyTypeFromDecl(Decl);
					TSharedPtr<FAngelscriptType> FieldType = FAngelscriptType::GetByAngelscriptTypeName(FieldTypeName);
					if (FieldType.IsValid())
					{
						FAngelscriptTypeUsage FieldUsage(FieldType);
						if (FieldUsage.GetDebuggerValue(BaseBytes + Field.OffsetBytes, Value))
						{
							Value.Name = FieldName;
							return true;
						}
					}
				}
			}
			if (UStruct* Struct = GetUnrealStruct(Usage))
			{
				for (TFieldIterator<FProperty> It(Struct); It; ++It)
				{
					FProperty* Property = *It;
					if (Property->GetName() == Member && Property->ArrayDim == 1)
					{
						FAngelscriptTypeUsage PropUsage = FAngelscriptTypeUsage::FromProperty(Property);
						if (PropUsage.IsValid() && PropUsage.GetDebuggerValue(Property->ContainerPtrToValuePtr<void>(Address), Value, Property))
						{
							Value.Name = Member;
							return true;
						}
					}
				}
			}
			return false;
		}
	};

	static bool IsTypeAlreadyDeclared(FAngelscriptBinds& Binds, const char* TypeName)
	{
		if (TypeName == nullptr || TypeName[0] == '\0')
		{
			return true;
		}
		if (Binds.IsRecording())
		{
			return false;
		}
		if (Binds.IsSharedDefinitions())
		{
			return Binds.GetActiveSharedDefinitions()->FindType(TypeName) != nullptr;
		}
		return Binds.GetTargetScriptEngine().GetTypeInfoByName(TypeName) != nullptr;
	}

	static bool DoesOwnerTypeExist(FAngelscriptBinds& Binds, const char* OwnerName)
	{
		if (OwnerName == nullptr || OwnerName[0] == '\0')
		{
			return false;
		}
		if (Binds.IsRecording())
		{
			return true;
		}
		if (Binds.IsSharedDefinitions())
		{
			return Binds.GetActiveSharedDefinitions()->FindType(OwnerName) != nullptr;
		}
		return Binds.GetTargetScriptEngine().GetTypeInfoByName(OwnerName) != nullptr;
	}

	static UClass* ResolveOwnerUClass(
		FAngelscriptBinds& Binds,
		const FString& OwnerName,
		TMap<FString, UClass*>& LazyClassMap,
		bool& bClassMapBuilt)
	{
		if (OwnerName.IsEmpty() || Binds.IsRecording())
		{
			return nullptr;
		}
		if (!Binds.IsSharedDefinitions())
		{
			TSharedPtr<FAngelscriptType> OwnerType = FAngelscriptType::GetByAngelscriptTypeName(Binds.GetTargetTypeDatabase(), OwnerName);
			if (OwnerType.IsValid())
			{
				FAngelscriptTypeUsage Usage(OwnerType);
				if (UClass* Class = OwnerType->GetClass(Usage))
				{
					return Class;
				}
			}
		}
		if (!bClassMapBuilt)
		{
			bClassMapBuilt = true;
			for (TObjectIterator<UClass> It; It; ++It)
			{
				UClass* Class = *It;
				if (Class != nullptr)
				{
					const FString CppName = FString(Class->GetPrefixCPP()) + Class->GetName();
					LazyClassMap.Add(CppName, Class);
				}
			}
		}
		return LazyClassMap.FindRef(OwnerName);
	}

	static void BindStructLifecycleAndFields(
		FAngelscriptBinds& Binds,
		const FModuleBindingTable* Table,
		uint32 StructIndex,
		const char* StructName)
	{
		const FStructRuntimeOps& Ops = Table->StructOps[StructIndex];
		const FStructBindMeta& Meta = Table->StructMeta[StructIndex];

		if (Ops.Construct != nullptr)
		{
			Binds.TryBindBehaviourDirectForTarget(
				FBindString(StructName),
				asBEHAVE_CONSTRUCT,
				FBindString("void f()"),
				MakeAsFuncPtr(reinterpret_cast<FTypeErasedFuncPtr>(Ops.Construct)),
				asCALL_CDECL_OBJFIRST,
				MakeAsCaller(MakeCaller(Ops.Construct), 1u));
		}

		if (Ops.CopyConstruct != nullptr)
		{
			const FString CopySig = FString::Printf(TEXT("void f(const %s& Other)"), UTF8_TO_TCHAR(StructName));
			Binds.TryBindBehaviourDirectForTarget(
				FBindString(StructName),
				asBEHAVE_CONSTRUCT,
				FBindString(CopySig),
				MakeAsFuncPtr(reinterpret_cast<FTypeErasedFuncPtr>(Ops.CopyConstruct)),
				asCALL_CDECL_OBJFIRST,
				MakeAsCaller(MakeCaller(Ops.CopyConstruct), 2u));
		}

		if (Ops.Destruct != nullptr)
		{
			Binds.TryBindBehaviourDirectForTarget(
				FBindString(StructName),
				asBEHAVE_DESTRUCT,
				FBindString("void f()"),
				MakeAsFuncPtr(reinterpret_cast<FTypeErasedFuncPtr>(Ops.Destruct)),
				asCALL_CDECL_OBJFIRST,
				MakeAsCaller(MakeCaller(Ops.Destruct), 1u));
		}

		if (Ops.Assign != nullptr)
		{
			const FString NameStr = UTF8_TO_TCHAR(StructName);
			const FString AssignSig = FString::Printf(TEXT("%s& opAssign(const %s& Other)"), *NameStr, *NameStr);
			Binds.TryBindMethodDirectForTarget(
				FBindString(StructName),
				FBindString(AssignSig),
				MakeAsFuncPtr(reinterpret_cast<FTypeErasedFuncPtr>(Ops.Assign)),
				asCALL_CDECL_OBJFIRST,
				MakeAsCaller(MakeCaller(Ops.Assign), 2u));
		}

		if (Ops.Equals != nullptr)
		{
			const FString EqualsSig = FString::Printf(TEXT("bool opEquals(const %s& Other) const"), UTF8_TO_TCHAR(StructName));
			Binds.TryBindMethodDirectForTarget(
				FBindString(StructName),
				FBindString(EqualsSig),
				MakeAsFuncPtr(reinterpret_cast<FTypeErasedFuncPtr>(Ops.Equals)),
				asCALL_CDECL_OBJFIRST,
				MakeAsCaller(MakeCaller(Ops.Equals), 2u));
		}

		// Addressable fields on pure C++ structs (owned exclusively by GStructMeta)
		if (Table->ClassFields != nullptr && Meta.FieldCount > 0u)
		{
			const uint32 EndIdx = FMath::Min(Meta.FieldOffset + Meta.FieldCount, Table->ClassFieldCount);
			for (uint32 i = Meta.FieldOffset; i < EndIdx; ++i)
			{
				const FFieldMeta& Field = Table->ClassFields[i];
				const char* Decl = SafePoolStr(Table, Field.DeclOffset);
				FAngelscriptType::FBindParams BindParams;
				BindParams.bCanRead = true;
				BindParams.bCanWrite = (Field.Flags & EFieldFlags::FieldReadOnly) == 0u;
				BindParams.bCanEdit = BindParams.bCanWrite;
				BindParams.bProtected = (Field.Flags & EFieldFlags::FieldProtected) != 0u;
				Binds.TryBindObjectPropertyForTarget(FBindString(StructName), FBindString(Decl), Field.OffsetBytes, &BindParams);
			}
		}
	}

	static FAngelscriptBinds::FDirectBindTraits MakeDirectBindTraits(uint32 FuncFlags)
	{
		FAngelscriptBinds::FDirectBindTraits Traits;
		Traits.bProtected = (FuncFlags & EFuncFlags::FuncProtected) != 0u;
		Traits.bGeneratedAccessor = (FuncFlags & EFuncFlags::FuncGeneratedAccessor) != 0u;
		Traits.bNoDiscard = (FuncFlags & EFuncFlags::FuncNoDiscard) != 0u;
		Traits.bEditorOnly = (FuncFlags & EFuncFlags::FuncEditorOnly) != 0u;
		Traits.bDeprecated = (FuncFlags & EFuncFlags::FuncDeprecated) != 0u;
		return Traits;
	}

	static bool OwnerHasMethodSafe(FAngelscriptBinds& OwnerBind, const FString& MethodName)
	{
		if (OwnerBind.IsRecording())
		{
			return OwnerBind.HasMethod(MethodName);
		}
		if (OwnerBind.GetTypeInfo() == nullptr)
		{
			return false;
		}
		return OwnerBind.HasMethod(MethodName);
	}

	static bool OwnerHasAccessorSafe(FAngelscriptBinds& OwnerBind, const FString& PropName)
	{
		if (OwnerBind.IsRecording())
		{
			return OwnerBind.HasGetter(PropName) || OwnerBind.HasSetter(PropName);
		}
		if (OwnerBind.GetTypeInfo() == nullptr)
		{
			return false;
		}
		return OwnerBind.HasGetter(PropName) || OwnerBind.HasSetter(PropName);
	}

	// Phase 1: Declare allowlisted pure C++ structs and unbound NoExport UScriptStructs
	AS_FORCE_LINK const FAngelscriptBind Bind_ModuleBindings_TypeDeclarations(
		TEXT("ModuleBindings.TypeDeclarations"),
		EAngelscriptBindPhase::TypeDeclarations,
		[](FAngelscriptBinds& Binds)
		{
			const TArray<const FModuleBindingTable*> Tables = RefreshDiscoveredTables();
			TSet<FString>* ClaimedStructs = Binds.IsRecording() ? nullptr : &Binds.GetTargetBindState().ClaimedModuleBindingStructs;
			if (ClaimedStructs != nullptr)
			{
				ClaimedStructs->Reset();
			}

			for (const FModuleBindingTable* Table : Tables)
			{
				if (Table->StructOps == nullptr || Table->StructMeta == nullptr || Table->StructCount == 0u)
				{
					continue;
				}
				for (uint32 i = 0u; i < Table->StructCount; ++i)
				{
					const FStructRuntimeOps& Ops = Table->StructOps[i];
					const FStructBindMeta& Meta = Table->StructMeta[i];
					const char* StructName = SafePoolStr(Table, Meta.NameOffset);
					if (StructName[0] == '\0' || Ops.SizeBytes == 0u)
					{
						continue;
					}
					if (IsTypeAlreadyDeclared(Binds, StructName))
					{
						continue;
					}

					FBindFlags Flags;
					Flags.bPOD = (Ops.Flags & AngelscriptBindingABI::EStructFlags::StructPOD) != 0u;
					Flags.Alignment = static_cast<int>(FMath::Max<uint32>(1u, Ops.AlignBytes));
					Flags.ExtraFlags = static_cast<asQWORD>(Meta.AppClassFlags);

					Binds.ValueClassWithTraitsForTarget(FBindString(StructName), Flags, static_cast<int32>(Ops.SizeBytes));
					if (ClaimedStructs != nullptr)
					{
						ClaimedStructs->Add(UTF8_TO_TCHAR(StructName));
					}
				}
			}
		});

	// Phase 2: Register table-driven FModuleBindingStructType instances
	AS_FORCE_LINK const FAngelscriptBind Bind_ModuleBindings_TypeInfrastructure(
		TEXT("ModuleBindings.TypeInfrastructure"),
		EAngelscriptBindPhase::TypeInfrastructure,
		[](FAngelscriptBinds& Binds)
		{
			const TArray<const FModuleBindingTable*> Tables = GetCachedDiscoveredTables();
			const TSet<FString>* ClaimedStructs = Binds.IsRecording() ? nullptr : &Binds.GetTargetBindState().ClaimedModuleBindingStructs;
			for (const FModuleBindingTable* Table : Tables)
			{
				if (Table->StructOps == nullptr || Table->StructMeta == nullptr || Table->StructCount == 0u)
				{
					continue;
				}
				for (uint32 i = 0u; i < Table->StructCount; ++i)
				{
					const FStructBindMeta& Meta = Table->StructMeta[i];
					const char* StructName = SafePoolStr(Table, Meta.NameOffset);
					const FString StructNameStr = UTF8_TO_TCHAR(StructName);
					if (ClaimedStructs != nullptr && !ClaimedStructs->Contains(StructNameStr))
					{
						continue;
					}
					if (!Binds.IsRecording()
						&& !Binds.IsSharedDefinitions()
						&& FAngelscriptType::GetByAngelscriptTypeName(Binds.GetTargetTypeDatabase(), StructNameStr).IsValid())
					{
						continue;
					}
					Binds.RegisterTypeForTarget(MakeShared<FModuleBindingStructType>(Table, i));
				}
			}
		});

	// Phase 4: Bind pure C++ struct lifecycles/fields and inject UFUNCTION direct pointers into ClassFunctionBindings
	// before Phase 5 ReflectionBindings (Bind_UStruct & Bind_BlueprintCallable).
	AS_FORCE_LINK const FAngelscriptBind Bind_ModuleBindings_GeneratedBindings(
		TEXT("ModuleBindings.GeneratedBindings"),
		EAngelscriptBindPhase::GeneratedBindings,
		[](FAngelscriptBinds& Binds)
		{
			const TArray<const FModuleBindingTable*> Tables = GetCachedDiscoveredTables();
			if (Tables.IsEmpty())
			{
				return;
			}

			int32 TotalStructsBound = 0;
			int32 TotalUFunctionsInjected = 0;
			TMap<FString, UClass*> LazyClassMap;
			bool bClassMapBuilt = false;
			const TSet<FString>* ClaimedStructs = Binds.IsRecording() ? nullptr : &Binds.GetTargetBindState().ClaimedModuleBindingStructs;

			for (const FModuleBindingTable* Table : Tables)
			{
				// 1. Struct lifecycle ops & fields for structs claimed in Phase 1
				if (Table->StructOps != nullptr && Table->StructMeta != nullptr)
				{
					for (uint32 i = 0u; i < Table->StructCount; ++i)
					{
						const char* StructName = SafePoolStr(Table, Table->StructMeta[i].NameOffset);
						if (ClaimedStructs != nullptr && !ClaimedStructs->Contains(UTF8_TO_TCHAR(StructName)))
						{
							continue;
						}
						BindStructLifecycleAndFields(Binds, Table, i, StructName);
						++TotalStructsBound;
					}
				}

				// 2. Inject UFUNCTION direct pointers into ClassFunctionBindings before Phase 5 Bind_BlueprintCallable
				if (!Binds.IsRecording()
					&& Table->ClassGroups != nullptr
					&& Table->FuncPtrs != nullptr
					&& Table->FuncCallers != nullptr
					&& Table->FuncMeta != nullptr)
				{
					for (uint32 g = 0u; g < Table->ClassGroupCount; ++g)
					{
						const FClassGroup& Group = Table->ClassGroups[g];
						if (Group.FuncCount == 0u)
						{
							continue;
						}
						const char* OwnerName = SafePoolStr(Table, Group.OwnerNameOffset);
						if (OwnerName[0] == '\0' || !DoesOwnerTypeExist(Binds, OwnerName))
						{
							continue;
						}
						UClass* OwnerUClass = ResolveOwnerUClass(Binds, UTF8_TO_TCHAR(OwnerName), LazyClassMap, bClassMapBuilt);
						if (OwnerUClass == nullptr)
						{
							continue;
						}

						const uint32 FuncEnd = FMath::Min(Group.FuncOffset + Group.FuncCount, Table->FuncCount);
						for (uint32 f = Group.FuncOffset; f < FuncEnd; ++f)
						{
							const FTypeErasedFuncPtr RawFn = Table->FuncPtrs[f];
							const FModuleBindingCallerFn RawCaller = Table->FuncCallers[f];
							const FFuncMeta& Meta = Table->FuncMeta[f];
							if (RawFn == nullptr || RawCaller == nullptr || (Meta.Flags & EFuncFlags::FuncIsUFunction) == 0u)
							{
								continue;
							}
#if !WITH_EDITOR
							if ((Meta.Flags & EFuncFlags::FuncEditorOnly) != 0u)
							{
								continue;
							}
#endif
							const char* Name = SafePoolStr(Table, Meta.NameOffset);
							const bool bIsStatic = (Meta.Flags & EFuncFlags::FuncIsStatic) != 0u;
							FAngelscriptFunctionBinding Binding;
							Binding.FunctionPointer = FGenericFuncPtr::Make(RawFn);
							Binding.FunctionCaller = MakeAsCaller(RawCaller, Meta.ParamCount);
							Binding.CallConv = bIsStatic ? EAngelscriptFunctionCallConv::Cdecl : EAngelscriptFunctionCallConv::CdeclObjFirst;
							Binding.Origin = EAngelscriptFunctionBindingOrigin::NativeModule;
							Binds.RegisterGeneratedFunctionBindingForTarget(OwnerUClass, UTF8_TO_TCHAR(Name), MoveTemp(Binding));
							++TotalUFunctionsInjected;
						}
					}
				}
			}

			UE_LOG(LogAngelscriptModuleBindings, Verbose,
				TEXT("Prepared %d module binding table(s) in Phase 4: structs=%d ufunctions_direct=%d"),
				Tables.Num(), TotalStructsBound, TotalUFunctionsInjected);
		});

	// Phase 7: Bind USTRUCT custom ctors/methods, non-UFUNCTION methods, operators, SharedDefinitions UFUNCTION
	// fallback, global/namespaced functions & variables, and allowlisted non-UPROPERTY fields after Reflection
	// and PostReflection bindings complete so TryBind* gracefully yields to any hand-written binding.
	AS_FORCE_LINK const FAngelscriptBind Bind_ModuleBindings_Finalization(
		TEXT("ModuleBindings.Finalization"),
		EAngelscriptBindPhase::Finalization,
		[](FAngelscriptBinds& Binds)
		{
			const TArray<const FModuleBindingTable*> Tables = GetCachedDiscoveredTables();
			if (Tables.IsEmpty())
			{
				return;
			}

			int32 TotalMethodsBound = 0;
			int32 TotalGlobalsBound = 0;
			int32 TotalFieldsBound = 0;

			for (const FModuleBindingTable* Table : Tables)
			{
				// 1. Class & struct methods, ctors, operators, and SharedDefinitions direct UFUNCTIONs
				if (Table->ClassGroups != nullptr && Table->FuncPtrs != nullptr && Table->FuncCallers != nullptr && Table->FuncMeta != nullptr)
				{
					for (uint32 g = 0u; g < Table->ClassGroupCount; ++g)
					{
						const FClassGroup& Group = Table->ClassGroups[g];
						if (Group.FuncCount == 0u)
						{
							continue;
						}
						const char* OwnerName = SafePoolStr(Table, Group.OwnerNameOffset);
						if (OwnerName[0] == '\0')
						{
							continue;
						}
						const bool bOwnerExists = DoesOwnerTypeExist(Binds, OwnerName);
						FAngelscriptBinds OwnerBind = bOwnerExists ? Binds.ExistingClassForTarget(FBindString(OwnerName)) : Binds;

						const uint32 FuncEnd = FMath::Min(Group.FuncOffset + Group.FuncCount, Table->FuncCount);
						for (uint32 f = Group.FuncOffset; f < FuncEnd; ++f)
						{
							const FTypeErasedFuncPtr RawFn = Table->FuncPtrs[f];
							const FModuleBindingCallerFn RawCaller = Table->FuncCallers[f];
							const FFuncMeta& Meta = Table->FuncMeta[f];
							if (RawFn == nullptr || RawCaller == nullptr)
							{
								continue;
							}
#if !WITH_EDITOR
							if ((Meta.Flags & EFuncFlags::FuncEditorOnly) != 0u)
							{
								continue;
							}
#endif
							const bool bIsUFunction = (Meta.Flags & EFuncFlags::FuncIsUFunction) != 0u;
							if (bIsUFunction && !Binds.IsSharedDefinitions())
							{
								continue;
							}

							const char* Sig = SafePoolStr(Table, Meta.SigOffset);
							const char* Name = SafePoolStr(Table, Meta.NameOffset);
							const bool bIsStatic = (Meta.Flags & EFuncFlags::FuncIsStatic) != 0u;
							const bool bIsCtor = (Meta.Flags & EFuncFlags::FuncIsConstructor) != 0u;
							const bool bIsGeneratedAccessor = (Meta.Flags & EFuncFlags::FuncGeneratedAccessor) != 0u;
							const FAngelscriptBinds::FDirectBindTraits Traits = MakeDirectBindTraits(Meta.Flags);
							const asSFuncPtr AsPtr = MakeAsFuncPtr(RawFn);
							const ASAutoCaller::FunctionCaller AsCaller = MakeAsCaller(RawCaller, Meta.ParamCount);

							if (bIsCtor)
							{
								if (!bOwnerExists)
								{
									continue;
								}
								if (Binds.TryBindBehaviourDirectForTarget(
									FBindString(OwnerName),
									asBEHAVE_CONSTRUCT,
									FBindString(Sig),
									AsPtr,
									asCALL_CDECL_OBJFIRST,
									AsCaller))
								{
									++TotalMethodsBound;
								}
							}
							else if (bIsStatic)
							{
								FAngelscriptBinds::FNamespace OwnerNs(Binds, FBindString(OwnerName));
								if (Binds.TryBindGlobalFunctionDirectForTarget(
									FBindString(Sig),
									AsPtr,
									asCALL_CDECL,
									AsCaller,
									nullptr,
									&Traits))
								{
									++TotalMethodsBound;
								}
							}
							else
							{
								if (!bOwnerExists)
								{
									continue;
								}
								// Existing C++ Get*/Set* methods always take precedence over generated field/bitfield accessors
								if (bIsGeneratedAccessor && Name[0] != '\0' && OwnerHasMethodSafe(OwnerBind, UTF8_TO_TCHAR(Name)))
								{
									continue;
								}
								if (Binds.TryBindMethodDirectForTarget(
									FBindString(OwnerName),
									FBindString(Sig),
									AsPtr,
									asCALL_CDECL_OBJFIRST,
									AsCaller,
									nullptr,
									&Traits))
								{
									++TotalMethodsBound;
								}
							}
						}
					}
				}

				// 2. Global & namespaced functions and variables
				if (Table->NamespaceGroups != nullptr)
				{
					for (uint32 n = 0u; n < Table->NamespaceGroupCount; ++n)
					{
						const FNamespaceGroup& Group = Table->NamespaceGroups[n];
						const char* NsName = SafePoolStr(Table, Group.NamespaceOffset);
						const bool bHasNs = (NsName[0] != '\0');

						auto BindGroupContent = [&]()
						{
							if (Table->GlobalVarPtrs != nullptr && Table->GlobalVarMeta != nullptr && Group.VarCount > 0u)
							{
								const uint32 VarEnd = FMath::Min(Group.VarOffset + Group.VarCount, Table->GlobalVarCount);
								for (uint32 v = Group.VarOffset; v < VarEnd; ++v)
								{
									const void* VarPtr = Table->GlobalVarPtrs[v];
									const char* Decl = SafePoolStr(Table, Table->GlobalVarMeta[v].DeclOffset);
									if (VarPtr != nullptr && Decl[0] != '\0' && Binds.TryBindGlobalVariableForTarget(FBindString(Decl), VarPtr))
									{
										++TotalGlobalsBound;
									}
								}
							}

							if (Table->FuncPtrs != nullptr && Table->FuncCallers != nullptr && Table->FuncMeta != nullptr && Group.FuncCount > 0u)
							{
								const uint32 FuncEnd = FMath::Min(Group.FuncOffset + Group.FuncCount, Table->FuncCount);
								for (uint32 f = Group.FuncOffset; f < FuncEnd; ++f)
								{
									const FTypeErasedFuncPtr RawFn = Table->FuncPtrs[f];
									const FModuleBindingCallerFn RawCaller = Table->FuncCallers[f];
									const FFuncMeta& Meta = Table->FuncMeta[f];
									if (RawFn == nullptr || RawCaller == nullptr)
									{
										continue;
									}
#if !WITH_EDITOR
									if ((Meta.Flags & EFuncFlags::FuncEditorOnly) != 0u)
									{
										continue;
									}
#endif
									const char* Sig = SafePoolStr(Table, Meta.SigOffset);
									const FAngelscriptBinds::FDirectBindTraits Traits = MakeDirectBindTraits(Meta.Flags);
									if (Binds.TryBindGlobalFunctionDirectForTarget(
										FBindString(Sig),
										MakeAsFuncPtr(RawFn),
										asCALL_CDECL,
										MakeAsCaller(RawCaller, Meta.ParamCount),
										nullptr,
										&Traits))
									{
										++TotalGlobalsBound;
									}
								}
							}
						};

						if (bHasNs)
						{
							FAngelscriptBinds::FNamespace NsScope(Binds, FBindString(NsName));
							BindGroupContent();
						}
						else
						{
							BindGroupContent();
						}
					}
				}

				// 3. Allowlisted non-UPROPERTY fields on UCLASS / USTRUCT
				if (Table->ClassGroups != nullptr && Table->ClassFields != nullptr && Table->ClassFieldCount > 0u)
				{
					for (uint32 g = 0u; g < Table->ClassGroupCount; ++g)
					{
						const FClassGroup& Group = Table->ClassGroups[g];
						if (Group.FieldCount == 0u)
						{
							continue;
						}
						const char* OwnerName = SafePoolStr(Table, Group.OwnerNameOffset);
						if (!DoesOwnerTypeExist(Binds, OwnerName))
						{
							continue;
						}

						FAngelscriptBinds OwnerBind = Binds.ExistingClassForTarget(FBindString(OwnerName));
						const uint32 FieldEnd = FMath::Min(Group.FieldOffset + Group.FieldCount, Table->ClassFieldCount);
						for (uint32 f = Group.FieldOffset; f < FieldEnd; ++f)
						{
							const FFieldMeta& Field = Table->ClassFields[f];
							const char* Decl = SafePoolStr(Table, Field.DeclOffset);
							const FString PropName = ExtractPropertyNameFromDecl(Decl);
							if (PropName.IsEmpty())
							{
								continue;
							}
							// Skip if an explicit/reflection getter/setter already exposes this name (both SharedDefinitions & live engine)
							if (OwnerHasAccessorSafe(OwnerBind, PropName))
							{
								continue;
							}
							FAngelscriptType::FBindParams BindParams;
							BindParams.bCanRead = true;
							BindParams.bCanWrite = (Field.Flags & EFieldFlags::FieldReadOnly) == 0u;
							BindParams.bCanEdit = BindParams.bCanWrite;
							BindParams.bProtected = (Field.Flags & EFieldFlags::FieldProtected) != 0u;
							if (Binds.TryBindObjectPropertyForTarget(FBindString(OwnerName), FBindString(Decl), Field.OffsetBytes, &BindParams))
							{
								++TotalFieldsBound;
							}
						}
					}
				}
			}

			UE_LOG(LogAngelscriptModuleBindings, Log,
				TEXT("Loaded %d module binding table(s): methods=%d globals=%d fields=%d"),
				Tables.Num(), TotalMethodsBound, TotalGlobalsBound, TotalFieldsBound);
		});
}

bool GAngelscriptHasLoadedModuleBindings()
{
	return AngelscriptModuleBindingsPrivate::GHasLoadedModuleBindings.load(std::memory_order_acquire);
}

bool GAngelscriptHasLoadedModuleBinding(const char* ModuleName)
{
	if (ModuleName == nullptr || ModuleName[0] == '\0')
	{
		return false;
	}
	if (!AngelscriptModuleBindingsPrivate::GHasRefreshedModuleBindings.load(std::memory_order_acquire))
	{
		AngelscriptModuleBindingsPrivate::RefreshDiscoveredTables();
	}
	const FString TargetModule = UTF8_TO_TCHAR(ModuleName);
	FScopeLock Lock(&AngelscriptModuleBindingsPrivate::GetRegistryLock());
	for (const AngelscriptBindingABI::FModuleBindingTable* Table : AngelscriptModuleBindingsPrivate::GetCachedDiscoveredTablesStorage())
	{
		if (!AngelscriptModuleBindingsPrivate::TableHasAnyBindings(Table))
		{
			continue;
		}
		const FString TableModName = UTF8_TO_TCHAR(AngelscriptModuleBindingsPrivate::SafePoolStr(Table, Table->ModuleNameOffset));
		if (TableModName.Equals(TargetModule, ESearchCase::IgnoreCase))
		{
			return true;
		}
	}
	return false;
}

void Angelscript_RegisterMonolithicModuleBindingTable(const AngelscriptBindingABI::FModuleBindingTable* Table)
{
	if (Table == nullptr)
	{
		return;
	}
	FScopeLock Lock(&AngelscriptModuleBindingsPrivate::GetRegistryLock());
	AngelscriptModuleBindingsPrivate::GetMonolithicTablesStorage().AddUnique(Table);
}

void Angelscript_RegisterModuleBindingTableForTesting(const AngelscriptBindingABI::FModuleBindingTable* Table)
{
	if (Table == nullptr)
	{
		return;
	}
	{
		FScopeLock Lock(&AngelscriptModuleBindingsPrivate::GetRegistryLock());
		AngelscriptModuleBindingsPrivate::GetTestTablesStorage().AddUnique(Table);
		AngelscriptModuleBindingsPrivate::GHasRefreshedModuleBindings.store(false, std::memory_order_release);
	}
	FAngelscriptBind::InvalidateSharedDefinitionsCollection();
}

void Angelscript_UnregisterModuleBindingTableForTesting(const AngelscriptBindingABI::FModuleBindingTable* Table)
{
	{
		FScopeLock Lock(&AngelscriptModuleBindingsPrivate::GetRegistryLock());
		AngelscriptModuleBindingsPrivate::GetTestTablesStorage().Remove(Table);
		auto& Cached = AngelscriptModuleBindingsPrivate::GetCachedDiscoveredTablesStorage();
		Cached.Remove(Table);
		AngelscriptModuleBindingsPrivate::RecomputeHasLoadedFlagLocked(Cached);
	}
	FAngelscriptBind::InvalidateSharedDefinitionsCollection();
}

int32_t Angelscript_GetDiscoveredModuleBindingTableCount()
{
	FScopeLock Lock(&AngelscriptModuleBindingsPrivate::GetRegistryLock());
	return static_cast<int32_t>(AngelscriptModuleBindingsPrivate::GetCachedDiscoveredTablesStorage().Num());
}

namespace UE::Angelscript::Private
{
	int32 LinkRuntimeBind_Binds_Bind_ModuleBindings()
	{
		return 1;
	}
}
