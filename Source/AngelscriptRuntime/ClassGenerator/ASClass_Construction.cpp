#include "ClassGenerator/ASFunction_CallHelpers.h"

#include "UObject/Package.h"
#include "UObject/UObjectThreadContext.h"
#include "UObject/StructOnScope.h"

#include "GameFramework/Actor.h"
#include "Components/ActorComponent.h"
#include "Components/SceneComponent.h"
#if WITH_EDITOR
#include "Animation/AnimInstance.h"
#include "Components/SkeletalMeshComponent.h"
#endif

static thread_local TArray<TUniquePtr<FObjectInitializer>> CurrentObjectInitializers;
bool GConstructASObjectWithoutDefaults = false;

namespace
{
	struct FRawScriptObjectType
	{
		asITypeInfo* ScriptType = nullptr;
		asIScriptEngine* ScriptEngine = nullptr;
		int32 ReferenceCount = 0;
		bool bDestructorCalled = false;
		bool bDestructionInProgress = false;
	};

	FRWLock GRawScriptObjectTypeLock;
	TMap<const void*, FRawScriptObjectType> GRawScriptObjectTypes;
}

void UASClass::RegisterRawScriptObject(void* ScriptObject, asITypeInfo* ScriptType)
{
	if (ScriptObject == nullptr || ScriptType == nullptr)
	{
		return;
	}

	FWriteScopeLock Lock(GRawScriptObjectTypeLock);
	GRawScriptObjectTypes.Add(
		ScriptObject,
		{ ScriptType, ScriptType->GetEngine(), 1 });
}

bool UASClass::AddRawScriptObjectReference(
	const void* ScriptObject,
	asITypeInfo* ExpectedScriptType)
{
	if (ScriptObject == nullptr || ExpectedScriptType == nullptr)
	{
		return false;
	}

	FWriteScopeLock Lock(GRawScriptObjectTypeLock);
	FRawScriptObjectType* const Registration =
		GRawScriptObjectTypes.Find(ScriptObject);
	if (Registration == nullptr
		|| Registration->ScriptType != ExpectedScriptType
		|| Registration->ReferenceCount <= 0)
	{
		return false;
	}

	if (!ensureMsgf(
		Registration->ReferenceCount < MAX_int32,
		TEXT("Raw AngelScript object reference count overflow")))
	{
		return true;
	}
	++Registration->ReferenceCount;
	return true;
}

bool UASClass::BeginReleaseRawScriptObjectReference(
	const void* ScriptObject,
	asITypeInfo* ExpectedScriptType,
	bool& bOutRunDestructor,
	bool& bOutFreeWithoutDestructor)
{
	bOutRunDestructor = false;
	bOutFreeWithoutDestructor = false;
	if (ScriptObject == nullptr || ExpectedScriptType == nullptr)
	{
		return false;
	}

	FWriteScopeLock Lock(GRawScriptObjectTypeLock);
	FRawScriptObjectType* const Registration =
		GRawScriptObjectTypes.Find(ScriptObject);
	if (Registration == nullptr
		|| Registration->ScriptType != ExpectedScriptType
		|| Registration->ReferenceCount <= 0)
	{
		return false;
	}

	if (Registration->ReferenceCount > 1)
	{
		--Registration->ReferenceCount;
		return true;
	}

	if (Registration->bDestructionInProgress)
	{
		// A second final release cannot retire storage while the generated
		// destructor is still using it. Treat it as handled and let the release
		// that began destruction complete the ownership transition.
		return true;
	}

	if (!Registration->bDestructorCalled)
	{
		Registration->bDestructorCalled = true;
		Registration->bDestructionInProgress = true;
		bOutRunDestructor = true;
		return true;
	}

	--Registration->ReferenceCount;
	bOutFreeWithoutDestructor = Registration->ReferenceCount == 0;
	return true;
}

bool UASClass::FinishReleaseRawScriptObjectReference(
	const void* ScriptObject,
	asITypeInfo* ExpectedScriptType)
{
	if (ScriptObject == nullptr || ExpectedScriptType == nullptr)
	{
		return false;
	}

	FWriteScopeLock Lock(GRawScriptObjectTypeLock);
	FRawScriptObjectType* const Registration =
		GRawScriptObjectTypes.Find(ScriptObject);
	if (Registration == nullptr
		|| Registration->ScriptType != ExpectedScriptType
		|| !Registration->bDestructionInProgress
		|| Registration->ReferenceCount <= 0)
	{
		return false;
	}

	Registration->bDestructionInProgress = false;
	--Registration->ReferenceCount;
	return Registration->ReferenceCount == 0;
}

void UASClass::UnregisterRawScriptObject(const void* ScriptObject)
{
	if (ScriptObject == nullptr)
	{
		return;
	}

	FWriteScopeLock Lock(GRawScriptObjectTypeLock);
	GRawScriptObjectTypes.Remove(ScriptObject);
}

void UASClass::UnregisterRawScriptObjectsForEngine(
	const asIScriptEngine* ScriptEngine)
{
	if (ScriptEngine == nullptr)
	{
		return;
	}

	FWriteScopeLock Lock(GRawScriptObjectTypeLock);
	for (auto It = GRawScriptObjectTypes.CreateIterator(); It; ++It)
	{
		if (It.Value().ScriptEngine == ScriptEngine)
		{
			It.RemoveCurrent();
		}
	}
}

asITypeInfo* UASClass::GetRawScriptObjectType(const void* ScriptObject)
{
	if (ScriptObject == nullptr)
	{
		return nullptr;
	}

	FReadScopeLock Lock(GRawScriptObjectTypeLock);
	if (const FRawScriptObjectType* const Registration =
		GRawScriptObjectTypes.Find(ScriptObject))
	{
		return Registration->ScriptType;
	}

	return nullptr;
}

UObject* UASClass::GetConstructingASObject()
{
	if (UASClass::OverrideConstructingObject != nullptr)
		return UASClass::OverrideConstructingObject;

	FUObjectThreadContext& ThreadContext = FUObjectThreadContext::Get();
	auto* Initializer = ThreadContext.TopInitializer();
	if (Initializer == nullptr)
		return nullptr;
	UObject* Object = Initializer->GetObj();
	if (Object == nullptr)
		return nullptr;

	//if (Object->GetClass()->ScriptTypePtr == nullptr)
	UASClass* asClass = UASClass::GetFirstASClass(Object);
	
	if (!asClass || asClass->ScriptTypePtr == nullptr)
		return nullptr;
	return Object;
}

static thread_local UObject* GASDefaultConstructorOuter = nullptr;
UASClass::FScopeSetDefaultConstructorOuter::FScopeSetDefaultConstructorOuter(UObject* NewOuter)
{
	PrevOuter = GASDefaultConstructorOuter;
	GASDefaultConstructorOuter = NewOuter;
}

UASClass::FScopeSetDefaultConstructorOuter::~FScopeSetDefaultConstructorOuter()
{
	GASDefaultConstructorOuter = PrevOuter;
}

UObject* UASClass::GetDefaultConstructorOuter()
{
	return GASDefaultConstructorOuter != nullptr ? GASDefaultConstructorOuter : GetTransientPackage();
}

void* UASClass::AllocScriptObject(class asITypeInfo* ScriptType, size_t Size)
{
	if (ScriptType == nullptr)
	{
		return nullptr;
	}

	if (ScriptType->GetFlags() & asOBJ_VALUE)
	{
		void* Mem = FMemory::Malloc(Size, ScriptType->alignment);
		FMemory::Memzero(Mem, Size);
		return Mem;
	}

	UASClass* Class = (UASClass*)ScriptType->GetUserData();
	if (Class == nullptr)
	{
		// The allocator hook is process-global, so a standalone raw SDK engine
		// reaches this callback even though its script types have not been turned
		// into UASClass instances. Preserve native AngelScript allocation for that
		// public-SDK path instead of entering the UObject construction route.
		void* Mem = FMemory::Malloc(Size, ScriptType->alignment);
		FMemory::Memzero(Mem, Size);
		RegisterRawScriptObject(Mem, ScriptType);
		return Mem;
	}

	/*
	
		This code comes from StaticConstructObject_Internal.

		In order to split it into an allocate and a native construct part
		it has been copied and split into AllocScriptObject and FinishConstructObject.

	*/

	auto* InClass = Class;
	auto* InOuter = GetDefaultConstructorOuter();
	auto InName = NAME_None;
	EObjectFlags InFlags = RF_NoFlags;
	auto InternalSetFlags = EInternalObjectFlags::None;
	UObject* InTemplate = nullptr;
	bool bCopyTransientsFromClassDefaults = false;
	FObjectInstancingGraph* InInstanceGraph = nullptr;
	bool bAssumeTemplateIsArchetype = false;

	UObject* Result = NULL;

	if (InOuter == GetTransientPackage())
		InFlags |= RF_Transient;

	// Subobjects are always created in the constructor, no need to re-create them unless their archetype != CDO or they're blueprint generated.
	// If the existing subobject is to be re-used it can't have BeginDestroy called on it so we need to pass this information to StaticAllocateObject.	
	const bool bIsNativeClass = InClass->HasAnyClassFlags(CLASS_Native | CLASS_Intrinsic);
	const bool bIsNativeFromCDO = bIsNativeClass &&
		(
			!InTemplate || 
			(InName != NAME_None && (bAssumeTemplateIsArchetype || InTemplate == UObject::GetArchetypeFromRequiredInfo(InClass, InOuter, InName, InFlags)))
		);
	const bool bCanRecycleSubObjects = false; // No recycling, we won't know we've done it in FinishConstructObject
	bool bRecycledSubobject = false;	
	Result = StaticAllocateObject(InClass, InOuter, InName, InFlags, InternalSetFlags, bCanRecycleSubObjects, &bRecycledSubobject);
	check(Result != NULL);

	// We delay destroying the initializer until we know our constructor has been called,
	// since it's script calling the constructor instead of our ClassConstructor static function.
	TUniquePtr<FObjectInitializer>& InitializerPtr = CurrentObjectInitializers.Emplace_GetRef(
		MakeUnique<FObjectInitializer>(
			Result, nullptr, EObjectInitializerOptions::InitializeProperties, nullptr
		)
	);

	(*Class->ClassConstructor)( *InitializerPtr );

	return Result;
}

static FORCEINLINE_DEBUGGABLE bool ExecuteInitializationFunction(
	UObject* Object, UASClass* Class, asIScriptFunction* Function, bool bDefaults, FString* OutDiagnostic = nullptr)
{
	const bool bScriptCDO = Object->HasAnyFlags(RF_ClassDefaultObject) && Object->GetClass() == Class;
	const TCHAR* Phase = bDefaults ? TEXT("defaults") : TEXT("constructor");
	FAngelscriptContext Context(Object, Function->GetEngine());
	if (!PrepareAngelscriptContext(Context, Function, *Class->GetPathName()))
	{
		if (bScriptCDO) Class->DefaultObjectInitializationError = FString::Printf(
			TEXT("Could not prepare script CDO %s for %s in %s"), Phase, *Class->GetPathName(), UTF8_TO_TCHAR(Function->GetDeclaration()));
		if (OutDiagnostic) *OutDiagnostic = FString::Printf(TEXT("Could not prepare %s for %s"), Phase, *Class->GetPathName());
		return false;
	}
	if (bDefaults) Context->m_executeVirtualCall = false;
	Context->SetObject(Object);
	const int32 Result = Context->Execute();
	if (Result == asEXECUTION_FINISHED) return true;
	if (bScriptCDO || OutDiagnostic)
	{
		FString Diagnostic;
		const char* Reason = Context->GetExceptionString();
		Diagnostic = FString::Printf(
			TEXT("Script %s%s failed for %s in %s (status %d): %s"), bScriptCDO ? TEXT("CDO ") : TEXT(""), Phase,
			*Class->GetPathName(), UTF8_TO_TCHAR(Function->GetDeclaration()), Result,
			Reason && *Reason ? UTF8_TO_TCHAR(Reason) : TEXT("execution did not finish"));
		int32 Column = 0;
		const char* Section = nullptr;
		const int32 Line = Context->GetExceptionLineNumber(&Column, &Section);
		if (Section && *Section) Diagnostic += FString::Printf(TEXT(" [%s:%d:%d]"), UTF8_TO_TCHAR(Section), Line, Column);
		if (bScriptCDO) Class->DefaultObjectInitializationError = Diagnostic;
		if (OutDiagnostic) *OutDiagnostic = Diagnostic;
	}
	return false;
}

static FORCEINLINE_DEBUGGABLE bool ExecuteDefaultsFunctions(UObject* Object, UASClass* Class, FString* OutDiagnostic = nullptr)
{
	if (Class->OwnerScriptEngine == nullptr) return true;
	TArray<asIScriptFunction*, TFixedAllocator<32>> DefaultsFunctions;
	for (UASClass* DefaultsClass = Class; DefaultsClass != nullptr; DefaultsClass = Cast<UASClass>(DefaultsClass->GetSuperClass()))
		if (DefaultsClass->DefaultsFunction != nullptr && DefaultsClass->OwnerScriptEngine != nullptr)
			DefaultsFunctions.Add(DefaultsClass->DefaultsFunction);
	for (int32 Index = DefaultsFunctions.Num() - 1; Index >= 0; --Index)
	{
		// Each class owns its defaults body. Stop the chain on the first failure.
		if (!ExecuteInitializationFunction(Object, Class, DefaultsFunctions[Index], true, OutDiagnostic)) return false;
	}
	return true;
}

void UASClass::ApplyScriptDefaults(UObject* Object)
{
	if (Object == nullptr) return;
	ExecuteDefaultsFunctions(Object, this);
}

bool UASClass::TryApplyScriptDefaults(UObject* Object, FString& OutDiagnostic)
{
	OutDiagnostic.Reset();
	return Object == nullptr || ExecuteDefaultsFunctions(Object, this, &OutDiagnostic);
}

static FORCEINLINE_DEBUGGABLE bool ExecuteConstructFunction(UObject* Object, UASClass* Class)
{
	const bool bScriptCDO = Object->HasAnyFlags(RF_ClassDefaultObject) && Object->GetClass() == Class;
	if (bScriptCDO) Class->DefaultObjectInitializationError.Reset();
	if (Class->ConstructFunction != nullptr && Class->OwnerScriptEngine != nullptr)
		return ExecuteInitializationFunction(Object, Class, Class->ConstructFunction, false);
	return true;
}

void UASClass::FinishConstructObject(class asIScriptObject* ScriptObject, class asITypeInfo* ScriptType)
{
	if (ScriptType == nullptr || ScriptType->GetUserData() == nullptr)
	{
		// See AllocScriptObject: raw SDK script types do not own a UASClass and
		// must not be converted to UObject during the generic construction finish.
		return;
	}

	UObject* Object = FAngelscriptEngine::AngelscriptToUObject(ScriptObject);
	const bool bIsScriptAllocation = CurrentObjectInitializers.Num() != 0 && CurrentObjectInitializers.Last()->GetObj() == Object;

	if (bIsScriptAllocation)
	{
		UASClass* TopClass = UASClass::GetFirstASClass(Object);

#if AS_CAN_HOTRELOAD
		bool bIsInTree = false;
		UASClass* CheckClass = TopClass;
		while (CheckClass != nullptr)
		{
			if (CheckClass->ScriptTypePtr == ScriptType)
			{
				bIsInTree = true;
				break;
			}
			CheckClass = Cast<UASClass>(CheckClass->GetSuperClass());
		}

		if (!bIsInTree)
		{
			CurrentObjectInitializers.RemoveAt(CurrentObjectInitializers.Num() - 1, 1, EAllowShrinking::No);
			return;
		}
#endif

		if (TopClass->ScriptTypePtr == ScriptType)
		{
			CurrentObjectInitializers.RemoveAt(CurrentObjectInitializers.Num() - 1, 1, EAllowShrinking::No);

			// Run the defaults function now that we've finished constructing the childmost script class
			ExecuteDefaultsFunctions(Object, TopClass);
		}
	}
}

bool UASClass::AbortConstructObject(
	class asIScriptObject* ScriptObject,
	class asITypeInfo* ScriptType)
{
	if (ScriptObject == nullptr || ScriptType == nullptr
		|| ScriptType->GetUserData() == nullptr)
	{
		return false;
	}

	UObject* const Object = FAngelscriptEngine::AngelscriptToUObject(ScriptObject);
	if (Object == nullptr)
	{
		return false;
	}

	int32 InitializerIndex = INDEX_NONE;
	for (int32 Index = CurrentObjectInitializers.Num() - 1; Index >= 0; --Index)
	{
		if (CurrentObjectInitializers[Index]->GetObj() == Object)
		{
			InitializerIndex = Index;
			break;
		}
	}

	ensureMsgf(InitializerIndex != INDEX_NONE,
		TEXT("Aborting AngelScript construction requires a matching FObjectInitializer"));
	if (InitializerIndex != INDEX_NONE)
	{
		CurrentObjectInitializers.RemoveAt(
			InitializerIndex, 1, EAllowShrinking::No);
	}

	// The Canonical VM has already unwound exactly the committed constructor
	// prefix and clears the allocation destination. Retire the incomplete
	// UObject without publishing script defaults or routing through the
	// complete-object script destructor; normal UObject GC owns final storage
	// reclamation and needs no deferred abort marker.
	Object->MarkAsGarbage();
	return true;
}

static FORCEINLINE_DEBUGGABLE void ApplyOverrideComponents(const FObjectInitializer& Initializer, AActor* Actor, UASClass* ScriptClass)
{
	// Child classes should apply override components first, this is the expected order that C++ does it in
	// The object initializer understands that child overrides are applied before parents
	for(int32 i = 0, Count = ScriptClass->OverrideComponents.Num(); i < Count; ++i)
	{
		auto& Override = ScriptClass->OverrideComponents[i];

		UClass* ComponentClass = Override.ComponentClass;
#if AS_CAN_HOTRELOAD
		//ComponentClass = ComponentClass->GetMostUpToDateClass();
		UASClass* asClass = Cast<UASClass>(ComponentClass);
		if (asClass != nullptr)
			ComponentClass = asClass->GetMostUpToDateClass();
#endif

		Initializer.SetDefaultSubobjectClass(Override.OverrideComponentName, ComponentClass);
		if (const FProperty* OverrideProperty = ScriptClass->FindPropertyByName(Override.VariableName))
		{
			PRAGMA_DISABLE_DEPRECATION_WARNINGS
			const_cast<FObjectInitializer&>(Initializer).AddPropertyToSubobjectExclusionList(OverrideProperty);
			PRAGMA_ENABLE_DEPRECATION_WARNINGS
		}
	}

	// Parent classes afterward
	if (UASClass* ParentClass = Cast<UASClass>(ScriptClass->GetSuperClass()))
	{
		ApplyOverrideComponents(Initializer, Actor, ParentClass);
	}
}
static FORCEINLINE_DEBUGGABLE void FillOverrideComponentVariablesForClass(AActor* Actor, UASClass* ScriptClass)
{
	for(int32 i = 0, Count = ScriptClass->OverrideComponents.Num(); i < Count; ++i)
	{
		auto& Override = ScriptClass->OverrideComponents[i];
		UActorComponent** VariablePtr = (UActorComponent**)((SIZE_T)Actor + Override.VariableOffset);
		UActorComponent* OverrideComponent = Cast<UActorComponent>(Actor->GetDefaultSubobjectByName(Override.OverrideComponentName));

		if (OverrideComponent == nullptr)
		{
			for (auto* CheckComponent : Actor->GetComponents())
			{
				if (CheckComponent->GetFName() == Override.OverrideComponentName)
				{
					OverrideComponent = CheckComponent;
					break;
				}
			}
		}

		if (OverrideComponent != nullptr)
			*VariablePtr = OverrideComponent;
	}
}

static FORCEINLINE_DEBUGGABLE void FillDefaultComponentVariablesForClass(AActor* Actor, UASClass* ScriptClass)
{
	for (int32 i = 0, Count = ScriptClass->DefaultComponents.Num(); i < Count; ++i)
	{
		const auto& DefaultComponent = ScriptClass->DefaultComponents[i];
		UActorComponent** VariablePtr = (UActorComponent**)((SIZE_T)Actor + DefaultComponent.VariableOffset);
		UActorComponent* FoundComponent = Cast<UActorComponent>(Actor->GetDefaultSubobjectByName(DefaultComponent.ComponentName));
		if (FoundComponent == nullptr)
		{
			for (UActorComponent* CheckComponent : Actor->GetComponents())
			{
				if (CheckComponent != nullptr && CheckComponent->GetFName() == DefaultComponent.ComponentName)
				{
					FoundComponent = CheckComponent;
					break;
				}
			}
		}
		if (FoundComponent != nullptr)
		{
			*VariablePtr = FoundComponent;
		}
	}
}

static FORCEINLINE_DEBUGGABLE void FillDefaultComponentVariables(AActor* Actor, UASClass* ScriptClass)
{
	if (UASClass* ParentClass = Cast<UASClass>(ScriptClass->GetSuperClass()))
	{
		FillDefaultComponentVariables(Actor, ParentClass);
	}
	FillDefaultComponentVariablesForClass(Actor, ScriptClass);
}

static FORCEINLINE_DEBUGGABLE void FillOverrideComponentVariables(AActor* Actor, UASClass* ScriptClass)
{
	if (UASClass* ParentClass = Cast<UASClass>(ScriptClass->GetSuperClass()))
		FillOverrideComponentVariables(Actor, ParentClass);

	FillOverrideComponentVariablesForClass(Actor, ScriptClass);
}


static FORCEINLINE_DEBUGGABLE void CreateDefaultComponents(const FObjectInitializer& Initializer, AActor* Actor, UASClass* ScriptClass)
{
	// Parent class should get a chance to create components first
	if (UASClass* ParentClass = Cast<UASClass>(ScriptClass->GetSuperClass()))
	{
		CreateDefaultComponents(Initializer, Actor, ParentClass);
	}

	TArray<TPair<USceneComponent*, int32>, TInlineAllocator<4>> DelayedComponentAttach;
	for(int32 i = 0, Count = ScriptClass->DefaultComponents.Num(); i < Count; ++i)
	{
		auto& DefaultComponent = ScriptClass->DefaultComponents[i];

		UActorComponent* Component;

		UClass* ComponentClass = DefaultComponent.ComponentClass;
#if AS_CAN_HOTRELOAD
		//ComponentClass = ComponentClass->GetMostUpToDateClass();
		UASClass* asClass = Cast<UASClass>(ComponentClass);
		if (asClass != nullptr)
			ComponentClass = asClass->GetMostUpToDateClass();
#endif

		if (WITH_EDITOR && DefaultComponent.bEditorOnly)
		{
			Component = (UActorComponent*)Initializer.CreateEditorOnlyDefaultSubobject(
				Actor,
				DefaultComponent.ComponentName,
				ComponentClass,
				false
			);
		}
		else
		{
			Component = (UActorComponent*)Initializer.CreateDefaultSubobject(
				Actor,
				DefaultComponent.ComponentName,
				ComponentClass,
				ComponentClass,
				true,
				false
			);
		}

		if (const FProperty* DefaultCompProperty = ScriptClass->FindPropertyByName(DefaultComponent.ComponentName))
		{
			PRAGMA_DISABLE_DEPRECATION_WARNINGS
			const_cast<FObjectInitializer&>(Initializer).AddPropertyToSubobjectExclusionList(DefaultCompProperty);
			PRAGMA_ENABLE_DEPRECATION_WARNINGS
		}

		// Handle the case where we tried to create an abstract component on a non-abstract actor class,
		// this should give an error.
		const UClass* ConstructedComponentClass = Component != nullptr ? Component->GetClass() : ComponentClass;
		AS_ENSURE(!ConstructedComponentClass->HasAnyClassFlags(CLASS_Abstract) || Actor->GetClass()->HasAnyClassFlags(CLASS_Abstract),
			TEXT("Attempted to instantiate abstract component of type %s on non-abstract actor of type %s"),
			*ConstructedComponentClass->GetName(), *Actor->GetClass()->GetName()
		);

		// Set the new component on the variable in the script class
		UActorComponent** VariablePtr = (UActorComponent**)((SIZE_T)Actor + DefaultComponent.VariableOffset);
		*VariablePtr = Component;

		// Handle attachments for scene components
		if (auto* SceneComponent = Cast<USceneComponent>(Component))
		{
			if (DefaultComponent.bIsRoot)
			{
				auto* PreviousRoot = Actor->GetRootComponent();

				// Component should become the root component
				SceneComponent->SetupAttachment(nullptr);
				Actor->SetRootComponent(SceneComponent);

				// Attach previous root component to this component
				if (PreviousRoot != nullptr)
					PreviousRoot->SetupAttachment(SceneComponent);
			}
			else if (DefaultComponent.Attach == NAME_None)
			{
				if (Actor->GetRootComponent() == nullptr)
				{
					// Component should become the root component, since we don't have any
					SceneComponent->SetupAttachment(nullptr);
					Actor->SetRootComponent(SceneComponent);
				}
				else
				{
					// Component should automatically be attached to the existing root component
					SceneComponent->SetupAttachment(Actor->GetRootComponent(), DefaultComponent.AttachSocket);
				}
			}
			else
			{
				// Attach the component later, when all components have been created
				DelayedComponentAttach.Add( TPair<USceneComponent*, int32>{ SceneComponent, i } );
			}
		}
	}

	for (auto& DelayedAttach : DelayedComponentAttach)
	{
		auto& DefaultComponent = ScriptClass->DefaultComponents[DelayedAttach.Value];

		// Find the component to attach to
		USceneComponent* AttachTo = nullptr;
		for (auto* CheckComponent : Actor->GetComponents())
		{
			if (CheckComponent->GetFName() == DefaultComponent.Attach)
			{
				if (auto* CheckSceneComponent = Cast<USceneComponent>(CheckComponent))
				{
					AttachTo = CheckSceneComponent;
					break;
				}
			}
		}

		// If we can't find the thing to attach to, attach to the root instead
		if (AttachTo == nullptr)
		{
			if (Actor->GetRootComponent() != nullptr)
			{
				DelayedAttach.Key->SetupAttachment(Actor->GetRootComponent(), DefaultComponent.AttachSocket);
			}
			else
			{
				DelayedAttach.Key->SetupAttachment(nullptr);
				Actor->SetRootComponent(DelayedAttach.Key);
			}
		}
		else
		{
			DelayedAttach.Key->SetupAttachment(AttachTo, DefaultComponent.AttachSocket);
		}
	}

	// Fill any override component variables with the right components
	FillOverrideComponentVariablesForClass(Actor, ScriptClass);
}

//WILL-EDIT



// Script CDOs replay their full constructor/default chain. Do not seed that replay
// with native values that already contain a parent script CDO's side effects.
static void CopyNativeConstructionProperties(UClass* NativeClass, void* Destination, const void* Source, const void* SkipIdenticalTo = nullptr)
{
	const EPropertyFlags UEOwnedProperties = CPF_Transient | CPF_DuplicateTransient | CPF_NonPIEDuplicateTransient
		| CPF_Config | CPF_GlobalConfig | CPF_InstancedReference | CPF_ContainsInstancedReference;
	for (FProperty* Property = NativeClass->PropertyLink; Property; Property = Property->PropertyLinkNext)
	{
		// UE owns config loading, transient state and default-subobject instancing.
		if (Property->HasAnyPropertyFlags(UEOwnedProperties)) continue;
		for (int32 Index = 0; Index < Property->ArrayDim; ++Index)
		{
			if (!SkipIdenticalTo || !Property->Identical_InContainer(Source, SkipIdenticalTo, Index))
				Property->CopySingleValue(
					Property->ContainerPtrToValuePtr<void>(Destination, Index),
					Property->ContainerPtrToValuePtr<void>(Source, Index));
		}
	}
}
static TSharedPtr<FStructOnScope> CaptureNativeCdoConstructorProperties(UObject* Object, UASClass* Class)
{
	if (!Object->HasAnyFlags(RF_ClassDefaultObject) || Object->GetClass() != Class || !Cast<UASClass>(Class->GetSuperClass())) return nullptr;
	auto Properties = MakeShared<FStructOnScope>(Class->CodeSuperClass);
	CopyNativeConstructionProperties(Class->CodeSuperClass, Properties->GetStructMemory(), Object);
	return Properties;
}

static void RestoreNativeCdoConstructorProperties(UObject* Object, UASClass* Class, const TSharedPtr<FStructOnScope>& Properties)
{
	if (Properties) CopyNativeConstructionProperties(Class->CodeSuperClass, Object, Properties->GetStructMemory());
}

static void RestoreBlueprintNativeConstructionProperties(UObject* Object, UASClass* Class, UObject* Archetype)
{
	// Blueprint's native fast list compares against the C++ CDO. A script ctor can
	// change even values omitted from that list, including an authored native value.
	if (Object->GetClass()->HasAnyClassFlags(CLASS_CompiledFromBlueprint))
	{
		if (!Archetype) Archetype = Object->GetArchetype();
		// Preserve native constructor state unless the Blueprint/template overrides the script CDO.
		UObject* ScriptDefaults = Class->GetDefaultObject(false);
		if (Archetype && ScriptDefaults) CopyNativeConstructionProperties(Class->CodeSuperClass, Object, Archetype, ScriptDefaults);
	}
}
void UASClass::StaticActorConstructor(const FObjectInitializer& Initializer)
{
	UObject* Object = Initializer.GetObj();
	UASClass* Class = GetFirstASClass(Object);
	asCObjectType* ScriptType = (asCObjectType*)Class->ScriptTypePtr;
	AActor* Actor = (AActor*)Object;

#if AS_CAN_HOTRELOAD
	const bool bApplyDefaults = !GConstructASObjectWithoutDefaults;
	GConstructASObjectWithoutDefaults = false;
#else
	const bool bApplyDefaults = true;
#endif

	// Apply override components
	ApplyOverrideComponents(Initializer, Actor, Class);

	// We need to run the C++ constructor first so everything is valid
	Class->CodeSuperClass->ClassConstructor(Initializer);

#if WITH_EDITOR
	// UAnimInstance::UAnimInstance() registers OnObjectsReinstanced for non-native,
	// non-CDO instances and later assumes GetOuter() is a USkeletalMeshComponent.
	// During structural reload, FBlueprintCompileReinstancer can construct duplicated
	// or transient objects with a UPackage outer; detach them to prevent CastChecked crashes.
	if (UAnimInstance* AnimInstance = Cast<UAnimInstance>(Object))
	{
		if (AnimInstance->GetOuter() == nullptr || !AnimInstance->GetOuter()->IsA<USkeletalMeshComponent>())
		{
			FCoreUObjectDelegates::OnObjectsReinstanced.RemoveAll(AnimInstance);
		}
	}
#endif
	Actor->PrimaryActorTick.bCanEverTick = Class->bCanEverTick;
	Actor->PrimaryActorTick.bStartWithTickEnabled = Class->bStartWithTickEnabled;

	// Construct the C++ part of the angelscript scriptobject
	const bool bIsScriptAllocation = CurrentObjectInitializers.Num() != 0 && CurrentObjectInitializers.Last()->GetObj() == Object;

	if (!bIsScriptAllocation && ScriptType != nullptr)
		new(Object) asCScriptObject(ScriptType);

#if WITH_AS_DEBUGVALUES
	// Init the object's debug value
	Object->Debug = Class->DebugValues.Instantiate(Object);
#endif

	//WILL-EDIT

	/*
	Right now I have two options it seems:
	1) Ensure all AS classes inherit from our own custom base so that events can be called
	2) Make one Custom component that we add to an actor that will call the actor and component
	events in place of the base.
	However neither of these are particularly good for firing off a BeginPlay with an actor that spawns
	later
	*/

	// Construct any default components we have marked in our hierarchy
	CreateDefaultComponents(Initializer, Actor, Class);

	if (!bIsScriptAllocation)
	{
		auto Construct = [Object, Class, bApplyDefaults]()
		{
			if (ExecuteConstructFunction(Object, Class) && bApplyDefaults) ExecuteDefaultsFunctions(Object, Class);
		};
		// Match UObject: script CDO defaults follow UE property and subobject initialization.
		if (Object->HasAnyFlags(RF_ClassDefaultObject) && Object->GetClass() == Class)
		{
			auto NativeProperties = CaptureNativeCdoConstructorProperties(Object, Class);
			USceneComponent* ConstructedRoot = Actor->GetRootComponent();
			const_cast<FObjectInitializer&>(Initializer).AddPropertyPostInitCallback(
				[Actor, Class, ConstructedRoot, NativeProperties = MoveTemp(NativeProperties), Construct = MoveTemp(Construct)]()
				{
					RestoreNativeCdoConstructorProperties(Actor, Class, NativeProperties);
					// UE's inherited-property initialization can copy a null native
					// root over the root selected by script default-subobject creation.
					if (ConstructedRoot) Actor->SetRootComponent(ConstructedRoot);
					FillDefaultComponentVariables(Actor, Class);
					FillOverrideComponentVariables(Actor, Class);
					Construct();
				});
		}
		else
		{
			Construct();
			UObject* Archetype = Initializer.GetArchetype();
			const_cast<FObjectInitializer&>(Initializer).AddPropertyPostInitCallback([Actor, Class, Archetype]()
			{
				RestoreBlueprintNativeConstructionProperties(Actor, Class, Archetype);
				FillDefaultComponentVariables(Actor, Class);
				FillOverrideComponentVariables(Actor, Class);
			});
		}
	}
}

void UASClass::StaticComponentConstructor(const FObjectInitializer& Initializer)
{
	UObject* Object = Initializer.GetObj();
	UASClass* Class = GetFirstASClass(Object);
	asCObjectType* ScriptType = (asCObjectType*)Class->ScriptTypePtr;
	UActorComponent* Component = (UActorComponent*)Object;

#if AS_CAN_HOTRELOAD
	const bool bApplyDefaults = !GConstructASObjectWithoutDefaults;
	GConstructASObjectWithoutDefaults = false;
#else
	const bool bApplyDefaults = true;
#endif

	// We need to run the C++ constructor first so everything is valid
	Class->CodeSuperClass->ClassConstructor(Initializer);

#if WITH_EDITOR
	// UAnimInstance::UAnimInstance() registers OnObjectsReinstanced for non-native,
	// non-CDO instances and later assumes GetOuter() is a USkeletalMeshComponent.
	// During structural reload, FBlueprintCompileReinstancer can construct duplicated
	// or transient objects with a UPackage outer; detach them to prevent CastChecked crashes.
	if (UAnimInstance* AnimInstance = Cast<UAnimInstance>(Object))
	{
		if (AnimInstance->GetOuter() == nullptr || !AnimInstance->GetOuter()->IsA<USkeletalMeshComponent>())
		{
			FCoreUObjectDelegates::OnObjectsReinstanced.RemoveAll(AnimInstance);
		}
	}
#endif
	Component->PrimaryComponentTick.bCanEverTick = Class->bCanEverTick;
	Component->PrimaryComponentTick.bStartWithTickEnabled = Class->bStartWithTickEnabled;

	// Construct the C++ part of the angelscript scriptobject
	const bool bIsScriptAllocation = CurrentObjectInitializers.Num() != 0 && CurrentObjectInitializers.Last()->GetObj() == Object;

	if (!bIsScriptAllocation && ScriptType != nullptr)
		new(Object) asCScriptObject(ScriptType);

#if WITH_AS_DEBUGVALUES
	// Init the object's debug value
	Object->Debug = Class->DebugValues.Instantiate(Object);
#endif

	if (!bIsScriptAllocation)
	{
		auto Construct = [Object, Class, bApplyDefaults]()
		{
			if (ExecuteConstructFunction(Object, Class) && bApplyDefaults) ExecuteDefaultsFunctions(Object, Class);
		};
		// Match UObject: run script CDO construction after UE initializes its properties.
		if (Object->HasAnyFlags(RF_ClassDefaultObject) && Object->GetClass() == Class)
		{
			auto NativeProperties = CaptureNativeCdoConstructorProperties(Object, Class);
			const_cast<FObjectInitializer&>(Initializer).AddPropertyPostInitCallback(
				[Object, Class, NativeProperties = MoveTemp(NativeProperties), Construct = MoveTemp(Construct)]()
				{
					RestoreNativeCdoConstructorProperties(Object, Class, NativeProperties);
					Construct();
				});
		}
		else
		{
			Construct();
			if (Object->GetClass()->HasAnyClassFlags(CLASS_CompiledFromBlueprint))
			{
				UObject* Archetype = Initializer.GetArchetype();
				const_cast<FObjectInitializer&>(Initializer).AddPropertyPostInitCallback(
					[Object, Class, Archetype]() { RestoreBlueprintNativeConstructionProperties(Object, Class, Archetype); });
			}
		}
	}
}

void UASClass::StaticObjectConstructor(const FObjectInitializer& Initializer)
{
	UObject* Object = Initializer.GetObj();
	UASClass* Class = GetFirstASClass(Object);
	asCObjectType* ScriptType = (asCObjectType*)Class->ScriptTypePtr;

#if AS_CAN_HOTRELOAD
	const bool bApplyDefaults = !GConstructASObjectWithoutDefaults;
	GConstructASObjectWithoutDefaults = false;
#else
	const bool bApplyDefaults = true;
#endif

	// We need to run the C++ constructor first so everything is valid
	Class->CodeSuperClass->ClassConstructor(Initializer);

#if WITH_EDITOR
	// UAnimInstance::UAnimInstance() registers OnObjectsReinstanced for non-native,
	// non-CDO instances and later assumes GetOuter() is a USkeletalMeshComponent.
	// During structural reload, FBlueprintCompileReinstancer can construct duplicated
	// or transient objects with a UPackage outer; detach them to prevent CastChecked crashes.
	if (UAnimInstance* AnimInstance = Cast<UAnimInstance>(Object))
	{
		if (AnimInstance->GetOuter() == nullptr || !AnimInstance->GetOuter()->IsA<USkeletalMeshComponent>())
		{
			FCoreUObjectDelegates::OnObjectsReinstanced.RemoveAll(AnimInstance);
		}
	}
#endif

#if WITH_AS_DEBUGVALUES
	// Init the object's debug value
	Object->Debug = Class->DebugValues.Instantiate(Object);
#endif

	// Construct the C++ part of the angelscript scriptobject
	const bool bIsScriptAllocation = CurrentObjectInitializers.Num() != 0 && CurrentObjectInitializers.Last()->GetObj() == Object;

	if (!bIsScriptAllocation && ScriptType != nullptr)
		new(Object) asCScriptObject(ScriptType);

	if (!bIsScriptAllocation)
	{
		auto Construct = [Object, Class, bApplyDefaults]()
		{
			if (ExecuteConstructFunction(Object, Class) && bApplyDefaults) ExecuteDefaultsFunctions(Object, Class);
		};
		// UE initializes newly declared script properties after the native C++
		// constructor. Build the script CDO after that initialization so instances
		// can copy its defaults, including authored Blueprint overrides.
		if (Object->HasAnyFlags(RF_ClassDefaultObject) && Object->GetClass() == Class)
			const_cast<FObjectInitializer&>(Initializer).AddPropertyPostInitCallback(MoveTemp(Construct));
		else Construct();
	}
}
