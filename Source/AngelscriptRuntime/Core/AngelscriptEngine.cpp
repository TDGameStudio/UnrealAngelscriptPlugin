#include "Core/AngelscriptEngine.h"
#include "Core/AngelscriptEngineInternal.h"

#include "AngelscriptBindDatabase.h"
#include "AngelscriptBinds.h"
#include "AngelscriptBindsInternal.h"
#include "AngelscriptDocs.h"
#include "AngelscriptInclude.h"
#include "AngelscriptMemoryTags.h"
#include "AngelscriptPerformanceStats.h"
#include "AngelscriptRuntimeModule.h"
#include "AngelscriptSourceProvider.h"
#include "AngelscriptSubsystem.h"
#include "Async/Async.h"
#include "Binds/Bind_Delegates.h"
#include "Binds/Bind_FName.h"
#include "Binds/Bind_Primitives.h"
#include "Binds/Bind_UEnum.h"
#include "Binds/Bind_UObject_Runtime.h"
#include "Binds/Bind_UStruct.h"
#include "Binds/BlueprintEventSignatureRegistry.h"
#include "Binds/Helper_GetTypeInfo.h"
#include "Binds/Helper_ToString.h"
#include "ClassGenerator/ASClass.h"
#include "ClassGenerator/ASStruct.h"
#include "ClassGenerator/AngelscriptClassGenerator.h"
#include "Core/AngelscriptEngineExtensionRegistry.h"
#include "Core/AngelscriptThreadingPolicy.h"
#include "Debugging/AngelscriptDebugServer.h"
#include "Engine/Engine.h"
#include "Engine/UserDefinedEnum.h"
#include "HAL/FileManager.h"
#include "HAL/MallocLeakDetection.h"
#include "HAL/PlatformProcess.h"
#include "HAL/PlatformTime.h"
#include "Misc/App.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "Misc/ScopeExit.h"
#include "Runtime/AngelscriptGlobalReferences.h"
#include "RuntimeJIT/AngelscriptJITCoordinator.h"
#include "StaticJIT/AngelscriptJITBindingContext.h"
#include "StaticJIT/AngelscriptJITLibraryRegistry.h"
#include "StaticJIT/AngelscriptJITLibraryRouter.h"
#include "StaticJIT/AngelscriptStaticJITGenerationSnapshot.h"
#include "StaticJIT/BytecodeJIT/StaticJITBinds.h"
#include "StaticJIT/StaticJITHeader.h"
#include "Templates/Atomic.h"
#include "Testing/AngelscriptBindExecutionObservation.h"
#include "Testing/AngelscriptEnumTableBaselineProbe.h"
#if WITH_DEV_AUTOMATION_TESTS || WITH_ANGELSCRIPT_TESTS
#include "Testing/AngelscriptScriptTestAutomation.h"
#endif
#include "Testing/AngelscriptScriptTestHotReloadRunner.h"
#include "Testing/AngelscriptScriptTestRunner.h"
#include "UObject/Package.h"
#include "UObject/ScriptDelegates.h"
#include "UObject/UObjectHash.h"
#include "UObject/UnrealType.h"

#if WITH_AS_COVERAGE
#include "Extension/CodeCoverage/AngelscriptCodeCoverage.h"
#endif

#include "StartAngelscriptHeaders.h"
#include "as_builder.h"
#include "as_context.h"
#include "as_definitions.h"
#include "as_module.h"
#include "as_namespace.h"
#include "as_objecttype.h"
#include "as_property.h"
#include "as_scriptengine.h"
#include "as_scriptfunction.h"
#include "as_thread.h"
#include "as_typeinfo.h"
#include "EndAngelscriptHeaders.h"

DEFINE_LOG_CATEGORY(Angelscript);

static TArray<FName> GLegacyStaticNames;
static TMap<FName, int32> GLegacyStaticNamesByIndex;

namespace AngelscriptStaticTypeInfo_Private
{
	static TArray<FAngelscriptStaticTypeInfoClearer>& GetClearers()
	{
		static TArray<FAngelscriptStaticTypeInfoClearer> Clearers;
		return Clearers;
		}
}

void FAngelscriptStaticTypeInfoRegistry::RegisterClearer(FAngelscriptStaticTypeInfoClearer Clearer)
{
	if (Clearer == nullptr)
	{
		return;
	}

	TArray<FAngelscriptStaticTypeInfoClearer>& Clearers = AngelscriptStaticTypeInfo_Private::GetClearers();
	if (!Clearers.Contains(Clearer))
	{
		Clearers.Add(Clearer);
	}
}

void FAngelscriptStaticTypeInfoRegistry::ClearForEngine(asIScriptEngine* ScriptEngine)
{
	if (ScriptEngine == nullptr)
	{
		return;
	}

	for (FAngelscriptStaticTypeInfoClearer Clearer : AngelscriptStaticTypeInfo_Private::GetClearers())
	{
		Clearer(ScriptEngine);
	}
}


FAngelscriptEngine::FAngelscriptEngine()
	: LifetimeToken(MakeShared<FAngelscriptEngineLifetimeToken>())
{
	bRuntimeContext = true;
}

FAngelscriptEngine::FAngelscriptEngine(FBindingConstruction)
	: LifetimeToken(MakeShared<FAngelscriptEngineLifetimeToken>())
{
	bBindingOnly = true;
}

FAngelscriptEngine::FAngelscriptEngine(const FAngelscriptEngineConfig& InConfig, const FAngelscriptEngineDependencies& InDependencies)
	: LifetimeToken(MakeShared<FAngelscriptEngineLifetimeToken>())
	, RuntimeConfig(InConfig)
	, Dependencies(InDependencies)
{
	if (RuntimeConfig.bOverridePackagedRuntimeReloadMode)
	{
		PackagedRuntimeReloadMode = RuntimeConfig.PackagedRuntimeReloadMode;
		PackagedRuntimeReloadScanIntervalSeconds = FMath::Max(
			0.1f,
			RuntimeConfig.PackagedRuntimeReloadScanIntervalSeconds);
	}

	// Editor source changes remain owned by AngelscriptEditor's directory
	// watcher and class-reinstancing path. This policy only governs a
	// non-editor Runtime engine, including packaged Development/Shipping.
	if (RuntimeConfig.bIsEditor)
	{
		PackagedRuntimeReloadMode =
			EAngelscriptPackagedRuntimeReloadMode::Disabled;
	}
	if (!Dependencies.SourceProvider.IsValid())
	{
		Dependencies.SourceProvider = MakeShared<FAngelscriptDiskSourceProvider>();
	}
}

#if WITH_ANGELSCRIPT_UNITTESTS
namespace
{
	TAtomic<int32> GStaticJITGenerationEngineCreateCount{0};
	TAtomic<int32> GStaticJITGenerationEngineLiveCount{0};
	TAtomic<int32> GStaticJITGenerationEnginePeakLiveCount{0};
}
#endif

FAngelscriptEngine::~FAngelscriptEngine()
{
	UE_LOG(Angelscript, Verbose, TEXT("[EngineLifecycle] Destroying engine=%p"), this);
	FlushPendingModuleCacheTasks();
#if WITH_ANGELSCRIPT_UNITTESTS
	if (RuntimeConfig.Purpose == EAngelscriptEnginePurpose::StaticJITGeneration)
	{
		--GStaticJITGenerationEngineLiveCount;
	}
#endif
	Shutdown();
}

FString FAngelscriptEngine::MakeModuleName(const FString& ModuleName) const
{
	return ModuleName;
}

TUniquePtr<FAngelscriptEngine> FAngelscriptEngine::Create(const FAngelscriptEngineConfig& InConfig, const FAngelscriptEngineDependencies& InDependencies)
{
	TUniquePtr<FAngelscriptEngine> EngineInstance = MakeUnique<FAngelscriptEngine>(InConfig, InDependencies);
	UE_LOG(Angelscript, Verbose, TEXT("[EngineLifecycle] Create -> %p (bSkipInitialCompile=%d)"),
		EngineInstance.Get(),
		InConfig.bSkipInitialCompile ? 1 : 0);
	const bool bInitialized = InConfig.bSkipInitialCompile
		? EngineInstance->InitializeWithoutInitialCompile()
		: EngineInstance->Initialize();
	if (!bInitialized)
	{
		EngineInstance.Reset();
	}
#if WITH_ANGELSCRIPT_UNITTESTS
	else if (InConfig.Purpose == EAngelscriptEnginePurpose::StaticJITGeneration)
	{
		++GStaticJITGenerationEngineCreateCount;
		++GStaticJITGenerationEngineLiveCount;
		const int32 LiveNow = GStaticJITGenerationEngineLiveCount;
		if (LiveNow > GStaticJITGenerationEnginePeakLiveCount)
		{
			GStaticJITGenerationEnginePeakLiveCount = LiveNow;
		}
	}
#endif
	return EngineInstance;
}

#if WITH_ANGELSCRIPT_UNITTESTS
int32 FAngelscriptEngine::GetStaticJITGenerationEngineCreateCountForTests()
{
	return GStaticJITGenerationEngineCreateCount;
}

int32 FAngelscriptEngine::GetStaticJITGenerationEngineLiveCountForTests()
{
	return GStaticJITGenerationEngineLiveCount;
}

int32 FAngelscriptEngine::GetStaticJITGenerationEnginePeakLiveCountForTests()
{
	return GStaticJITGenerationEnginePeakLiveCount;
}

void FAngelscriptEngine::ResetStaticJITGenerationEngineCreateCountForTests()
{
	GStaticJITGenerationEngineCreateCount = 0;
	GStaticJITGenerationEnginePeakLiveCount =
		static_cast<int32>(GStaticJITGenerationEngineLiveCount);
}
#endif

#if WITH_EDITOR && ENGINE_MAJOR_VERSION >= 5
	void AngelscriptResolveObjectPtr(void** PointerToObjectPtr)
	{
		(void)((FObjectPtr*)PointerToObjectPtr)->Get();
	}
#endif

bool FAngelscriptEngine::IsInitialized()
{
	if (FAngelscriptEngineContextStack::Peek() != nullptr)
	{
		return true;
	}

#if WITH_DEV_AUTOMATION_TESTS || WITH_ANGELSCRIPT_TESTS
	if (FAngelscriptEngineContextStack::IsEngineResolutionSuppressedForTesting())
	{
		return false;
	}
#endif


	return false;
}

UObject* FAngelscriptEngine::TryGetCurrentWorldContextObject()
{
	if (FAngelscriptEngine* CurrentEngine = TryGetCurrentEngine())
	{
		return CurrentEngine->GetCurrentWorldContextObject();
	}

	return GAmbientWorldContext;
}

bool FAngelscriptEngine::ShouldUseEditorScriptsForCurrentContext()
{
	if (FAngelscriptEngine* CurrentEngine = TryGetCurrentEngine())
	{
		return CurrentEngine->ShouldUseEditorScripts();
	}

	return false;
}

bool FAngelscriptEngine::IsScriptDevelopmentModeForCurrentContext()
{
	if (FAngelscriptEngine* Eng = TryGetCurrentEngine()) return Eng->bScriptDevelopmentMode;
	return false;
}

FAngelscriptEngine* FAngelscriptEngine::TryGetCurrentEngine()
{
	if (asIScriptContext* ActiveContext = asGetActiveContext())
	{
		return TryGetByScriptEngine(ActiveContext->GetEngine());
	}

	if (FAngelscriptEngine* ScopedEngine = FAngelscriptEngineContextStack::Peek())
	{
		return ScopedEngine;
	}

#if WITH_DEV_AUTOMATION_TESTS || WITH_ANGELSCRIPT_TESTS
	if (FAngelscriptEngineContextStack::IsEngineResolutionSuppressedForTesting())
	{
		return nullptr;
	}
#endif


	return nullptr;
}

namespace
{
	uint8 GAngelscriptRuntimeEngineOwnerUserDataKey = 0;
#if WITH_DEV_AUTOMATION_TESTS || WITH_ANGELSCRIPT_TESTS
	uint64 GBindingNativeEngineAllocationCount = 0;
#endif
}

asPWORD GetAngelscriptRuntimeEngineOwnerUserDataType()
{
	return reinterpret_cast<asPWORD>(&GAngelscriptRuntimeEngineOwnerUserDataKey);
}

FAngelscriptEngine* FAngelscriptEngine::TryGetByScriptEngine(
	const asIScriptEngine* ScriptEngine)
{
	if (ScriptEngine == nullptr)
	{
		return nullptr;
	}

	FAngelscriptEngine* const Owner = static_cast<FAngelscriptEngine*>(
		ScriptEngine->GetUserData(
			GetAngelscriptRuntimeEngineOwnerUserDataType()));
	return Owner != nullptr && Owner->Engine == ScriptEngine
		? Owner
		: nullptr;
}

#if WITH_DEV_AUTOMATION_TESTS || WITH_ANGELSCRIPT_TESTS
uint64 FAngelscriptEngine::GetBindingNativeEngineAllocationCountForTesting()
{
	return GBindingNativeEngineAllocationCount;
}
#endif

static void SeedHostClassFunctionBindings(FAngelscriptBindState& State,
    const UE::Angelscript::Private::FAngelscriptBindCollection& Host)
{
    for (const auto& ClassEntry : Host.GetHostClassFunctionBindings())
    {
        auto& TargetFunctions = State.ClassFunctionBindings.FindOrAdd(ClassEntry.Key);
        for (const auto& FunctionEntry : ClassEntry.Value)
        {
            TargetFunctions.FindOrAdd(FunctionEntry.Key, FunctionEntry.Value);
        }
    }
}

TUniquePtr<FAngelscriptEngine> FAngelscriptEngine::CreateForBindings(FAngelscriptBindingDiagnostic& Diagnostic)
{
	Diagnostic.Stage = EAngelscriptBindingStage::Recording;
	if (!FAngelscriptBind::PrepareForEngineInitialization(Diagnostic.Message))
	{
		return {};
	}

	if (!FAngelscriptBind::EnsureSharedDefinitionsCollection(Diagnostic.Message))
	{
		return {};
	}

	const UE::Angelscript::Private::FAngelscriptBindCollection* Host =
		FAngelscriptBind::GetSharedDefinitionsCollection();
	if (!Host)
	{
		Diagnostic.Message = TEXT("Process host collection is unavailable after capture.");
		return {};
	}

	return CreateForBindings(*Host, Diagnostic);
}

TUniquePtr<FAngelscriptEngine> FAngelscriptEngine::CreateForBindings(
	const UE::Angelscript::Private::FAngelscriptBindCollection& Collection,
	FAngelscriptBindingDiagnostic& Diagnostic)
{
	Diagnostic = {};
	Diagnostic.Stage = EAngelscriptBindingStage::Engine;
	const asCDefinitions* Graph = Collection.GetSharedDefinitions();
	if (!Graph || Graph->GetState() != asEDefinitionState::Frozen)
	{
		Diagnostic.Message = TEXT("CreateForBindings requires a frozen HostProcess collection.");
		return {};
	}
	auto Owner = TUniquePtr<FAngelscriptEngine>(new FAngelscriptEngine(FBindingConstruction{}));
	Owner->Engine = static_cast<asCScriptEngine*>(asCreateScriptEngine());
#if WITH_DEV_AUTOMATION_TESTS || WITH_ANGELSCRIPT_TESTS
	++GBindingNativeEngineAllocationCount;
#endif
	if (!Owner->Engine)
	{
		Diagnostic.Message = TEXT("Could not create the native binding Engine.");
		return {};
	}
	Owner->Engine->SetUserData(Owner.Get(), GetAngelscriptRuntimeEngineOwnerUserDataType());
	Owner->Engine->SetNativeReferenceCastCallback(&AngelscriptEngineBuilderJoin_Private::CastNativeUObjectReference);
	Owner->TypeDatabase = MakeUnique<FAngelscriptTypeDatabase>();
	Owner->BindState = MakeUnique<FAngelscriptBindState>();
	Owner->BindState->SkipBindNames = Collection.GetHostSkipFunctionNames();
	Owner->BindState->SkipBindClasses = Collection.GetHostSkipClasses();
	SeedHostClassFunctionBindings(*Owner->BindState, Collection);
	Owner->ToStringList = MakeUnique<TArray<FToStringType>>();
	const asERegistrationResult Injected = Owner->Engine->InjectDefinitions(*Graph);
	if (Injected != asERegistrationResult::Succeeded
		&& Injected != asERegistrationResult::AlreadyRegistered)
	{
		Diagnostic.Message = TEXT("Could not inject the retained HostProcess graph.");
		return {};
	}
	Owner->bReadyForPublication = true;
	Diagnostic = {};
	return Owner;
}

asERegistrationResult FAngelscriptEngine::InjectDefinitions(const asCDefinitions& Graph)
{
	if (!Engine)
	{
		return asERegistrationResult::InvalidState;
	}
	return Engine->InjectDefinitions(Graph);
}

const FAngelscriptTypeBindInfoInstallation* FAngelscriptEngine::GetBindingInstallation() const { return nullptr; }
asIScriptContext* FAngelscriptEngine::GetBindingContext() const { return BindingContexts.IsEmpty() ? nullptr : BindingContexts[0]; }
int32 FAngelscriptEngine::GetBindingContextCount() const { return BindingContexts.Num(); }
bool FAngelscriptEngine::IsBindingEngine() const { return bBindingOnly; }

asIScriptContext* FAngelscriptEngine::CreateBindingContext()
{
	if (!bBindingOnly || bShuttingDownBindings || !Engine) return nullptr;
	auto* Context = Engine->CreateContext();
	if (Context) BindingContexts.Add(Context);
	return Context;
}

void FAngelscriptEngine::ShutdownBindings()
{
	if (bShuttingDownBindings) return;
	bShuttingDownBindings = true;
	if (Engine) Engine->SetNativeReferenceCastCallback(nullptr);
	bReadyForPublication = false;
	for (auto* Context : BindingContexts)
	{
		Context->Abort();
		Context->Unprepare();
		Context->Release();
	}
	BindingContexts.Reset();
	auto* ScriptEngine = Engine;
	if (ScriptEngine)
	{
		// Keep the owner address valid through native cleanup and sidecar release.
		AngelscriptEngineBuilderJoin_Private::ClearEngineTypeContext(ScriptEngine);
		ScriptEngine->AddRef();
		ScriptEngine->ShutDownAndRelease();
	}
	TypeDatabase.Reset();
	BindState.Reset();
	if (ScriptEngine)
	{
		ScriptEngine->SetUserData(nullptr, GetAngelscriptRuntimeEngineOwnerUserDataType());
		Engine = nullptr;
		ScriptEngine->Release();
	}
	LifetimeToken.Reset();
}

FAngelscriptEngine* FAngelscriptEngine::TryGetGlobalEngine()
{
	return TryGetCurrentEngine();
}

void FAngelscriptEngine::SetGlobalEngine(FAngelscriptEngine* InEngine)
{
	SyncAmbientWorldContextFromCurrentEngine();
}

void FAngelscriptEngine::AssignWorldContext(UObject* NewWorldContext)
{
	if (FAngelscriptEngine* CurrentEngine = TryGetCurrentEngine())
	{
		CurrentEngine->WorldContextObject = NewWorldContext;
	}

	SetAmbientWorldContext(NewWorldContext);
}

FAngelscriptEngine& FAngelscriptEngine::Get()
{
	FAngelscriptEngine* CurrentEngine = TryGetCurrentEngine();
	if (UNLIKELY(CurrentEngine == nullptr))
	{
		UE_LOG(Angelscript, Error, TEXT("[EngineResolve] Get() failed: no engine available. contextStack=%d. "
			"Likely missing FAngelscriptEngineScope in the calling context."),
			GAngelscriptEngineContextStack.Num());
	}
	checkf(CurrentEngine != nullptr, TEXT("Attempted to use angelscript manager before initialization. Make sure FAngelscriptRuntimeModule::InitializeAngelscript has been called."));
	return *CurrentEngine;
}

FAngelscriptEngine& FAngelscriptEngine::GetOrCreate()
{
	FAngelscriptEngine* CurrentEngine = TryGetCurrentEngine();
	checkf(CurrentEngine != nullptr, TEXT("GetOrCreate() is deprecated. Engine must be created by RuntimeModule or Subsystem."));
	return *CurrentEngine;
}

bool FAngelscriptEngine::DestroyGlobal()
{
	return false;
}


bool FAngelscriptEngine::ShouldInitializeThreaded()
{
	if (RuntimeConfig.bIsEditor)
	{
		return RuntimeConfig.bForceThreadedInitialize;
	}

#if AS_USE_BIND_DB
	// Defensive measure (pending verification), NOT a known hard requirement.
	//
	// Hazelight upstream runs cooked initialization on a worker thread by default and it
	// works there, so threaded cooked init is not inherently unsafe. The cooked crash we
	// originally chased was actually an ordering bug: Load(Binds.Cache) ran before this
	// engine's owned FAngelscriptBindDatabase was constructed, so the cache populated the
	// fallback LegacyBindDatabase and bind-time readers saw an empty database (every
	// reflected engine type unregistered). That root cause is fixed in Initialize_AnyThread()
	// by constructing BindDatabase before the Load call.
	//
	// We still force game-thread init for cooked builds as a precaution, because this fork's
	// engine-scoped-state refactor may have introduced other worker-thread hazards that have
	// not yet been validated against a packaged build. Once a threaded cooked run is verified
	// end-to-end, this block can be removed to regain upstream's parallel-init startup.
	if (!RuntimeConfig.bForceThreadedInitialize)
	{
		return false;
	}
#endif

	return !RuntimeConfig.bSkipThreadedInitialize;
}

namespace
{
	bool ExecuteThreadedInitializationAndWait(TFunction<bool()> InitializationWork)
	{
		TAtomic<bool> bInitializationDone(false);
		TAtomic<bool> bInitializationSucceeded(false);
		AsyncTask(
			ENamedThreads::AnyHiPriThreadHiPriTask,
			[InitializationWork = MoveTemp(InitializationWork),
			 &bInitializationDone,
			 &bInitializationSucceeded]() mutable
			{
				bInitializationSucceeded.Store(InitializationWork());
				bInitializationDone.Store(true);
			});

		while (!bInitializationDone.Load())
		{
			FCoreDelegates::OnAsyncLoadingFlushUpdate.Broadcast();
			FTaskGraphInterface::Get().ProcessThreadUntilIdle(ENamedThreads::GameThread);
			FPlatformProcess::Sleep(0.002f);
		}

		return bInitializationSucceeded.Load();
	}

}

#if WITH_DEV_AUTOMATION_TESTS || WITH_ANGELSCRIPT_TESTS
ANGELSCRIPTRUNTIME_API bool GAngelscriptRunThreadedInitializationResultTransportForTesting(
	const bool bWorkerResult)
{
	return ExecuteThreadedInitializationAndWait([bWorkerResult]()
	{
		return bWorkerResult;
	});
}
#endif



bool FAngelscriptEngine::Initialize()
{
	NextCompileASTRetentionPolicy = RuntimeConfig.InitialASTRetentionPolicy;
	if (bReadyForPublication)
	{
		return true;
	}
	if (Engine != nullptr)
	{
		return false;
	}

	bReadyForPublication = false;
	FAngelscriptEngineScope ScopedInitializingEngine(*this);

	PreInitialize_GameThread();

	if (ShouldInitializeThreaded())
	{
		const bool bInitializationSucceeded = ExecuteThreadedInitializationAndWait([this]()
		{
			FGCScopeGuard GCLock;

			auto* RealGameThreadTLD = GameThreadTLD;
			GameThreadTLD = asCThreadManager::GetLocalData();
			GameThreadTLD->primaryContext = RealGameThreadTLD->primaryContext;

			const bool bSucceeded = Initialize_AnyThread();

			GameThreadTLD->primaryContext = nullptr;
			GameThreadTLD = RealGameThreadTLD;
			return bSucceeded;
		});

		if (!bInitializationSucceeded)
		{
			#if WITH_DEV_AUTOMATION_TESTS || WITH_ANGELSCRIPT_TESTS
			FAngelscriptBindExecutionObservation::RecordPublicationResult(this, false);
			#endif
			return false;
		}
	}
	else
	{
		if (!Initialize_AnyThread())
		{
			#if WITH_DEV_AUTOMATION_TESTS || WITH_ANGELSCRIPT_TESTS
			FAngelscriptBindExecutionObservation::RecordPublicationResult(this, false);
			#endif
			return false;
		}
	}

	PostInitialize_GameThread();
	bReadyForPublication = true;
	if (RuntimeConfig.Purpose != EAngelscriptEnginePurpose::StaticJITGeneration)
	{
		FAngelscriptEngineExtensionRegistry::Get().AttachEngine(*this);
		bExtensionsAttached = true;
	}
	#if WITH_DEV_AUTOMATION_TESTS || WITH_ANGELSCRIPT_TESTS
	FAngelscriptBindExecutionObservation::RecordPublicationResult(this, true);
	#endif
	return true;
}

bool FAngelscriptEngine::InitializeWithoutInitialCompile()
{
	if (Engine != nullptr)
	{
		return bReadyForPublication;
	}
	NextCompileASTRetentionPolicy = RuntimeConfig.InitialASTRetentionPolicy;
	bReadyForPublication = false;
	FAngelscriptEngineScope ScopedInitializingEngine(*this);

	bSimulateCooked = RuntimeConfig.bSimulateCooked;
	bTestErrors = RuntimeConfig.bTestErrors;
	bForcePreprocessEditorCode = RuntimeConfig.bForcePreprocessEditorCode;
	bOverrideTargetPreprocessorFlags =
		RuntimeConfig.bOverrideTargetPreprocessorFlags;
	bTargetEditor = RuntimeConfig.bTargetEditor;
	bTargetEditorOnlyData = RuntimeConfig.bTargetEditorOnlyData;
	bTargetRelease = RuntimeConfig.bTargetRelease;
	bTargetTest = RuntimeConfig.bTargetTest;
	bUseEditorScripts = WITH_EDITOR
		&& ((RuntimeConfig.bIsEditor && !RuntimeConfig.bRunningCommandlet) || bForcePreprocessEditorCode)
		&& !bSimulateCooked;
	bCollectStaticJITCompatibilityBinds =
		RuntimeConfig.bCollectStaticJITCompatibilityBinds;
	bScriptDevelopmentMode = RuntimeConfig.bIsEditor || RuntimeConfig.bDevelopmentMode;

	PreInitialize_GameThread();

	Engine->SetEngineProperty(asEP_ALLOW_UNSAFE_REFERENCES, 1);
	Engine->SetEngineProperty(asEP_USE_CHARACTER_LITERALS, 1);
	Engine->SetEngineProperty(asEP_ALLOW_MULTILINE_STRINGS, 1);
	Engine->SetEngineProperty(asEP_SCRIPT_SCANNER, 1);
	Engine->SetEngineProperty(asEP_OPTIMIZE_BYTECODE, 1);
	Engine->SetEngineProperty(asEP_AUTO_GARBAGE_COLLECT, 0);
	Engine->SetEngineProperty(asEP_ALTER_SYNTAX_NAMED_ARGS, 1);
	Engine->SetEngineProperty(asEP_DISALLOW_VALUE_ASSIGN_FOR_REF_TYPE, 1);
	Engine->SetEngineProperty(asEP_ALLOW_IMPLICIT_HANDLE_TYPES, 1);
	Engine->SetEngineProperty(asEP_REQUIRE_ENUM_SCOPE, 1);
	Engine->SetEngineProperty(asEP_ALWAYS_IMPL_DEFAULT_CONSTRUCT, 1);
	Engine->SetEngineProperty(asEP_ALWAYS_IMPL_DEFAULT_COPY, 1);
	Engine->SetEngineProperty(asEP_ALWAYS_IMPL_DEFAULT_COPY_CONSTRUCT, 1);
	Engine->SetEngineProperty(asEP_MEMBER_INIT_MODE, 0);
	Engine->SetEngineProperty(asEP_TYPECHECK_SWITCH_ENUMS, 1);
	Engine->SetEngineProperty(asEP_FLOAT_IS_FLOAT64, ConfigSettings->bScriptFloatIsFloat64 ? 1 : 0);
	Engine->SetEngineProperty(asEP_ALLOW_DOUBLE_TYPE, ConfigSettings->bDeprecateDoubleType ? 0 : 1);
	Engine->SetEngineProperty(asEP_WARN_ON_FLOAT_CONSTANTS_FOR_DOUBLES, ConfigSettings->bWarnOnFloatConstantsForDoubleValues ? 1 : 0);
	Engine->SetEngineProperty(asEP_WARN_INTEGER_DIVISION, ConfigSettings->bWarnIntegerDivision ? 1 : 0);

	Engine->SetEngineProperty(asEP_AUTOMATIC_IMPORTS, 1);

	// Editor-hosted generation must configure target-dependent bytecode
	// properties exactly as the requested packaged target would. Shipping/Test
	// builds omit line cues even though the commandlet host has debug support.
#if UE_BUILD_SHIPPING || UE_BUILD_TEST
	const bool bBuildWithoutLineCues = true;
#else
	const bool bBuildWithoutLineCues =
		bOverrideTargetPreprocessorFlags && bTargetRelease;
#endif
	if (bBuildWithoutLineCues)
	{
		Engine->SetEngineProperty(asEP_BUILD_WITHOUT_LINE_CUES, 1);
	}

	Engine->SetMessageCallback(asFUNCTION(LogAngelscriptError), 0, asCALL_CDECL);
	Engine->SetContextCallbacks(&AngelscriptRequestContext, &AngelscriptReturnContext, nullptr);

	// Construct the engine's owned databases as direct TUniquePtr<...> fields
	// on FAngelscriptEngine.
	if (!TypeDatabase.IsValid())
	{
		TypeDatabase = MakeUnique<FAngelscriptTypeDatabase>();
	}
	if (!BindState.IsValid())
	{
		BindState = MakeUnique<FAngelscriptBindState>();
	}
	if (!ToStringList.IsValid())
	{
		ToStringList = MakeUnique<TArray<FToStringType>>();
	}
	if (!BindDatabase.IsValid())
	{
		LLM_SCOPE_BYTAG(Angelscript);
		BindDatabase = MakeUnique<FAngelscriptBindDatabase>();
	}
	if (!BlueprintEventSignatureRegistry.IsValid())
	{
		BlueprintEventSignatureRegistry = MakeUnique<FBlueprintEventSignatureRegistry>();
	}
	if (!DocumentationState.IsValid())
	{
		DocumentationState = MakeUnique<FAngelscriptDocumentationState>();
	}
#if AS_CAN_GENERATE_JIT
	if (!NativeFormState.IsValid())
	{
		NativeFormState = MakeUnique<FAngelscriptNativeFormState>();
	}
#endif

	{
		FAngelscriptEngineScope ScopedTestingEngine(*this);
		if (!BindScriptTypes())
		{
			#if WITH_DEV_AUTOMATION_TESTS || WITH_ANGELSCRIPT_TESTS
			FAngelscriptBindExecutionObservation::RecordPublicationResult(this, false);
			#endif
			return false;
		}
		if (TypeDatabase.IsValid())
		{
			AngelscriptEngineHostTypes_Private::SeedHostScriptObjectType(*TypeDatabase);
			if (BindDatabase.IsValid())
			{
				AngelscriptEngineHostTypes_Private::SeedHostScriptDelegateTypes(*TypeDatabase, *BindDatabase);
			}
		}
	}
	if (RuntimeConfig.Purpose != EAngelscriptEnginePurpose::StaticJITGeneration)
	{
		GameThreadTLD->primaryContext = CreateContext();
	}
	bIsInitialCompileFinished = true;

#if WITH_AS_DEBUGSERVER
	const int32 EffectiveDebugServerPort = StartupRequest.DebugServerPort.IsSet()
		? StartupRequest.DebugServerPort.GetValue()
		: RuntimeConfig.DebugServerPort;
	if (RuntimeConfig.Purpose != EAngelscriptEnginePurpose::StaticJITGeneration
		&& EffectiveDebugServerPort > 0)
	{
		DebugServer = new FAngelscriptDebugServer(this, EffectiveDebugServerPort);
	}
#endif

#if WITH_AS_COVERAGE
	if (RuntimeConfig.Purpose != EAngelscriptEnginePurpose::StaticJITGeneration)
	{
		FAngelscriptCodeCoverageExtension::EnsureAttached(*this);
	}
#endif

	bReadyForPublication = true;
	if (RuntimeConfig.Purpose != EAngelscriptEnginePurpose::StaticJITGeneration)
	{
		FAngelscriptEngineExtensionRegistry::Get().AttachEngine(*this);
		bExtensionsAttached = true;
	}
	#if WITH_DEV_AUTOMATION_TESTS || WITH_ANGELSCRIPT_TESTS
	FAngelscriptBindExecutionObservation::RecordPublicationResult(this, true);
	#endif
	return true;
}


FAngelscriptTypeDatabase* FAngelscriptEngine::GetTypeDatabase() const
{
	// TUniquePtr<>::Get() returns nullptr when empty, preserving the
	// pre-flatten "nullptr before Initialize*()" contract without needing
	// an extra IsValid() guard.
	return TypeDatabase.Get();
}

FAngelscriptBindState* FAngelscriptEngine::GetBindState() const
{
	return BindState.Get();
}

FBlueprintEventSignatureRegistry* FAngelscriptEngine::GetBlueprintEventSignatureRegistry() const
{
	return BlueprintEventSignatureRegistry.Get();
}

FAngelscriptDocumentationState* FAngelscriptEngine::GetDocumentationState() const
{
	return DocumentationState.Get();
}

#if AS_CAN_GENERATE_JIT
FAngelscriptNativeFormState* FAngelscriptEngine::GetNativeFormState() const
{
	return NativeFormState.Get();
}

FAngelscriptNativeFormState* FAngelscriptEngine::EnsureNativeFormState()
{
	check(Engine != nullptr && bCollectStaticJITCompatibilityBinds);
	if (!NativeFormState)
		NativeFormState = MakeUnique<FAngelscriptNativeFormState>();
	return NativeFormState.Get();
}
#endif

TArray<FToStringType>* FAngelscriptEngine::GetToStringList() const
{
	return ToStringList.Get();
}

FAngelscriptBindDatabase* FAngelscriptEngine::GetBindDatabase() const
{
	return BindDatabase.Get();
}

#if WITH_DEV_AUTOMATION_TESTS || WITH_ANGELSCRIPT_TESTS
int32 FAngelscriptEngine::GetLocalPooledContextCountForTesting(asIScriptEngine* ScriptEngine)
{
	int32 MatchCount = 0;
	for (asCContext* Context : GAngelscriptContextPool.FreeContexts)
	{
		if (Context != nullptr && (ScriptEngine == nullptr || Context->GetEngine() == ScriptEngine))
		{
			++MatchCount;
		}
	}

	return MatchCount;
}

FAngelscriptProcessPackageReferenceCounts
FAngelscriptEngine::GetProcessPackageReferenceCountsForTesting()
{
	FAngelscriptProcessPackageReferenceCounts Counts;
	Counts.AngelscriptPackage = GAngelscriptPackageRefCount;
	return Counts;
}

int32 FAngelscriptEngine::GetToStringEntryCountForTesting() const
{
	if (TArray<FToStringType>* List = GetToStringList())
	{
		return List->Num();
	}
	return 0;
}

FAngelscriptBindDatabase& FAngelscriptEngine::GetBindDatabaseForTesting() const
{
	check(BindDatabase.IsValid());
	return *BindDatabase;
}

void FAngelscriptEngine::SetUseEditorScriptsForTesting(bool bEnabled)
{
	bUseEditorScripts = bEnabled;
}
#endif

const FName& FAngelscriptEngine::GetStaticName(int32 Index)
{
	return GetStaticNames()[Index];
}

FName FAngelscriptEngine::ResolveStaticName(
	const int32 Index,
	const FString& CanonicalName)
{
	const FName ExpectedName(*CanonicalName);
	const TArray<FName>& Names = GetStaticNames();
	if (Names.IsValidIndex(Index) && Names[Index] == ExpectedName)
	{
		return Names[Index];
	}

	// Cache V2 may execute this bytecode in a fresh Engine whose static-name
	// registration order differs from the producer. The index is only a hot-path
	// hint; canonical text is the cross-Engine authority and needs no table write.
	return ExpectedName;
}

bool FAngelscriptEngine::TryGetStaticName(int32 Index, FName& OutName)
{
	const TArray<FName>& Names = GetStaticNames();
	if (!Names.IsValidIndex(Index))
	{
		return false;
	}

	OutName = Names[Index];
	return true;
}

static FCriticalSection GAngelscriptStaticNamesMutex;

int32 FAngelscriptEngine::GetOrAddStaticName(FName Name)
{
	FScopeLock Lock(&GAngelscriptStaticNamesMutex);
	TArray<FName>* Names = &GLegacyStaticNames;
	TMap<FName, int32>* NamesByIndex = &GLegacyStaticNamesByIndex;
	if (FAngelscriptEngine* CurrentEngine = TryGetCurrentEngine())
	{
		Names = &CurrentEngine->StaticNames;
		NamesByIndex = &CurrentEngine->StaticNamesByIndex;
	}

	if (int32* FoundIndex = NamesByIndex->Find(Name))
	{
		return *FoundIndex;
	}

	const int32 Index = Names->Emplace(Name);
	NamesByIndex->Add(Name, Index);
	return Index;
}

int32 FAngelscriptEngine::GetStaticNameCount()
{
	return GetStaticNames().Num();
}

void FAngelscriptEngine::ReserveStaticNames(int32 Count)
{
	FScopeLock Lock(&GAngelscriptStaticNamesMutex);
	if (FAngelscriptEngine* CurrentEngine = TryGetCurrentEngine())
	{
		CurrentEngine->StaticNames.Reserve(Count);
		CurrentEngine->StaticNamesByIndex.Reserve(Count);
		return;
	}

	GLegacyStaticNames.Reserve(Count);
	GLegacyStaticNamesByIndex.Reserve(Count);
}

void FAngelscriptEngine::ResetStaticNames()
{
	FScopeLock Lock(&GAngelscriptStaticNamesMutex);
	if (FAngelscriptEngine* CurrentEngine = TryGetCurrentEngine())
	{
		CurrentEngine->StaticNames.Reset();
		CurrentEngine->StaticNamesByIndex.Reset();
		return;
	}

	GLegacyStaticNames.Reset();
	GLegacyStaticNamesByIndex.Reset();
}

void FAngelscriptEngine::AddStaticNameFromPrecompiled(FName Name)
{
	TArray<FName>* Names = &GLegacyStaticNames;
	TMap<FName, int32>* NamesByIndex = &GLegacyStaticNamesByIndex;
	if (FAngelscriptEngine* CurrentEngine = TryGetCurrentEngine())
	{
		Names = &CurrentEngine->StaticNames;
		NamesByIndex = &CurrentEngine->StaticNamesByIndex;
	}

	const int32 Index = Names->Add(Name);
	NamesByIndex->Add(Name, Index);
}

const TArray<FName>& FAngelscriptEngine::GetStaticNames()
{
	if (FAngelscriptEngine* CurrentEngine = TryGetCurrentEngine())
	{
		return CurrentEngine->StaticNames;
	}

	return GLegacyStaticNames;
}

bool FAngelscriptEngine::DiscardModule(const TCHAR* ModuleName)
{
	if (Engine == nullptr)
		return false;

	AngelscriptEngineBuilderJoin_Private::RemovePublishedScriptSet(Engine, FString(ModuleName));

	asIScriptEngine* ScriptEngine = Engine;
	ReleaseContextsForScriptEngine(GAngelscriptContextPool.FreeContexts, ScriptEngine);
	{
		FScopeLock Lock(&GlobalContextPoolLock);
		ReleaseContextsForScriptEngine(GlobalContextPool, ScriptEngine);
	}

	const FString InternalModuleName = MakeModuleName(ModuleName);
	const bool bIsTransientCodeMode = TransientCodeModeModules.Remove(InternalModuleName) > 0;
	TSharedPtr<FAngelscriptModuleDesc> ModuleToDiscard = GetModule(ModuleName);
	asCModule* ScriptModuleToDiscard = ModuleToDiscard.IsValid() && ModuleToDiscard->ScriptModule != nullptr
		? static_cast<asCModule*>(ModuleToDiscard->ScriptModule)
		: nullptr;
	auto AnsiName = StringCast<ANSICHAR>(*InternalModuleName);
	if (ScriptModuleToDiscard == nullptr || Engine->scriptModulesByName.FindFirst(AnsiName.Get()) != ScriptModuleToDiscard)
	{
		return false;
	}

	asCDefinitions* TransientDefinitions = bIsTransientCodeMode && ModuleToDiscard.IsValid()
		? AngelscriptEngineBuilderJoin_Private::ScriptSetFromHost(*ModuleToDiscard)
		: nullptr;

	ScriptModuleToDiscard->RemoveTypesAndGlobalsFromEngineAvailability();
	if (TransientDefinitions != nullptr)
	{
		TArray<asCDefinitions*> RetiredSets;
		RetiredSets.Add(TransientDefinitions);
		Engine->RetireDefinitionSets(RetiredSets);
	}
	ScriptModuleToDiscard->Discard();
	if (bIsTransientCodeMode)
	{
		Engine->DeleteDiscardedModules();
	}

	if (ModuleToDiscard.IsValid())
	{
		if (ModuleToDiscard->ScriptModule != nullptr)
		{
			ModulesByScriptModule.Remove(ModuleToDiscard->ScriptModule);
		}

		for (const TSharedRef<FAngelscriptClassDesc>& Class : ModuleToDiscard->Classes)
		{
			if (UASClass* ScriptClass = Cast<UASClass>(Class->Class))
			{
				ScriptClass->ScriptTypePtr = nullptr;
				ScriptClass->OwnerScriptEngine = nullptr;
				ScriptClass->ConstructFunction = nullptr;

				for (TFieldIterator<UFunction> FunctionIt(ScriptClass, EFieldIteratorFlags::ExcludeSuper); FunctionIt; ++FunctionIt)
				{
					if (UASFunction* ScriptFunction = Cast<UASFunction>(*FunctionIt))
					{
						ScriptFunction->ScriptFunction = nullptr;
						ScriptFunction->ValidateFunction = nullptr;
					}
				}
			}

			if (UASStruct* ScriptStruct = Cast<UASStruct>(Class->Struct))
			{
				ScriptStruct->ScriptType = nullptr;
				ScriptStruct->UpdateScriptType();
			}

			ActiveClassesByName.Remove(Class->ClassName);
		}

		for (const TSharedRef<FAngelscriptEnumDesc>& Enum : ModuleToDiscard->Enums)
		{
			ActiveEnumsByName.Remove(Enum->EnumName);
		}

		for (const TSharedRef<FAngelscriptDelegateDesc>& Delegate : ModuleToDiscard->Delegates)
		{
			ActiveDelegatesByName.Remove(Delegate->DelegateName);
		}

		for (const FAngelscriptModuleDesc::FCodeSection& Section : ModuleToDiscard->Code)
		{
			const FFilenamePair FilenamePair{ Section.AbsoluteFilename, Section.RelativeFilename, Section.VirtualPath };
			FileHotReloadState.Remove(MakeSourceStateKey(FilenamePair));
			if (!Section.RelativeFilename.IsEmpty())
			{
				FileHotReloadState.Remove(Section.RelativeFilename);
			}
			PreviouslyFailedReloadFiles.Remove(FilenamePair);
			QueuedFullReloadFiles.Remove(FilenamePair);
			Diagnostics.Remove(Section.AbsoluteFilename);
			LastEmittedDiagnostics.Remove(Section.AbsoluteFilename);
		}

		FileChangesDetectedForReload.RemoveAll([&ModuleToDiscard](const FFilenamePair& FilenamePair)
		{
			for (const FAngelscriptModuleDesc::FCodeSection& Section : ModuleToDiscard->Code)
			{
				if (FilenamePair.AbsolutePath == Section.AbsoluteFilename && FilenamePair.RelativePath == Section.RelativeFilename)
				{
					return true;
				}
			}

			return false;
		});

		FileDeletionsDetectedForReload.RemoveAll([&ModuleToDiscard](const FFilenamePair& FilenamePair)
		{
			for (const FAngelscriptModuleDesc::FCodeSection& Section : ModuleToDiscard->Code)
			{
				if (FilenamePair.AbsolutePath == Section.AbsoluteFilename && FilenamePair.RelativePath == Section.RelativeFilename)
				{
					return true;
				}
			}

			return false;
		});
	}

	//[UE++]: Remove module record from ActiveModules so GetModuleByModuleName returns null after discard
	ActiveModules.Remove(InternalModuleName);
	if (!bIsTransientCodeMode)
	{
		RebuildFunctionRouteSnapshot();
		if (JITCoordinator != nullptr)
		{
			JITCoordinator->ProcessRuntimeSafePoint(*this);
		}
	}
	//[UE--]
	return true;
}

// Set once an owned engine is released during process exit. Game-thread only; the
// exit purge that reads it is single-threaded, so a plain bool is sufficient.
static bool GAngelscriptEnginesReleasedForExit = false;

#if WITH_ANGELSCRIPT_NATIVE_MODULE_FUNCTION_ADDRESS
void GAngelscriptNativeModuleFunctionBindingUnregisterEngine(FAngelscriptEngine& Engine);
#endif

bool FAngelscriptEngine::AreEnginesReleasedForExit()
{
	return GAngelscriptEnginesReleasedForExit;
}

#if WITH_DEV_AUTOMATION_TESTS || WITH_ANGELSCRIPT_TESTS
void FAngelscriptEngine::EnsureScriptTestHotReloadRunnerForTesting()
{
	if (ScriptTestHotReloadRunner == nullptr)
	{
		ScriptTestHotReloadRunner =
			new FAngelscriptScriptTestHotReloadRunner();
	}
}
#endif

void FAngelscriptEngine::Shutdown()
{
	if (bRuntimeContext)
	{
		Stop();
		return;
	}
	if (bBindingOnly)
	{
		ShutdownBindings(); return;
	}
	bReadyForPublication = false;
	const bool bStaticJITGeneration = RuntimeConfig.Purpose
		== EAngelscriptEnginePurpose::StaticJITGeneration;
	const bool bHadAttachedExtensions = bExtensionsAttached;
	bExtensionsAttached = false;
	const bool bHadInitializedEngine = Engine != nullptr;

	if (bPackagedRuntimeReloadQueued)
	{
		bPackagedRuntimeReloadQueued = false;
		FAngelscriptRuntimeReloadResult Cancelled;
		Cancelled.Outcome = EAngelscriptRuntimeReloadOutcome::Cancelled;
		Cancelled.Diagnostics =
			TEXT("The queued Runtime reload was cancelled by Engine shutdown.");
		CompletedPackagedRuntimeReloadResult.Emplace(MoveTemp(Cancelled));
	}

	const bool bShouldReleaseOwnedEngine = Engine != nullptr;

	UE_LOG(Angelscript, Verbose, TEXT("[EngineLifecycle] Shutdown engine=%p hadEngine=%s willRelease=%s"),
		this,
		bHadInitializedEngine ? TEXT("true") : TEXT("false"),
		bShouldReleaseOwnedEngine ? TEXT("true") : TEXT("false"));

#if WITH_ANGELSCRIPT_NATIVE_MODULE_FUNCTION_ADDRESS
	// The native-module bridge keeps explicit engine targets so late feature
	// arrival and unload can update each engine-owned binding table. Detach this
	// target before BindState is reset; queued replay then observes an invalidated
	// target record instead of retaining a raw engine pointer past Shutdown().
	GAngelscriptNativeModuleFunctionBindingUnregisterEngine(*this);
#endif

	if (!bStaticJITGeneration && bHadInitializedEngine && IsInGameThread())
	{
		// Active reflected tests retain script functions, suite instances, and
		// callbacks owned by this engine. Cancel the leaves and close the
		// suite-level Automation session before any AS-owned state is detached
		// or released.
		FAngelscriptScriptTestRunner::CancelEngine(
			this,
			TEXT("The owning AngelScript engine is shutting down."));
#if WITH_DEV_AUTOMATION_TESTS || WITH_ANGELSCRIPT_TESTS
		FAngelscriptScriptTestAutomation::Get()
			.CancelEngineBeforeShutdown(this);
#endif
	}

	// The automatic hot-reload scheduler owns a separate All-hook session.
	// Destroy it while engine extensions and the old script generation are
	// still usable so its destructor can run AfterAll safely.
	if (ScriptTestHotReloadRunner != nullptr)
	{
		delete ScriptTestHotReloadRunner;
		ScriptTestHotReloadRunner = nullptr;
	}

	if (bHadAttachedExtensions)
	{
		FAngelscriptEngineExtensionRegistry::Get().DetachEngine(*this);
	}

#if WITH_AS_COVERAGE
	// Full initialization can attach coverage before direct binding completes.
	// Clean that one extension precisely when initialization fails before the
	// registry lifecycle begins; never broadcast a detach to unrelated extensions.
	if (!bStaticJITGeneration)
	{
		FAngelscriptCodeCoverageExtension::EnsureDetached(*this);
	}
#endif

#if !UE_BUILD_SHIPPING
	if (OnScreenMessagesHandle.IsValid())
	{
		FCoreDelegates::OnGetOnScreenMessages.Remove(
			OnScreenMessagesHandle);
		OnScreenMessagesHandle.Reset();
	}
#endif

	// Single-owner releases: the engine releases its own fields directly.
#if WITH_AS_DEBUGSERVER
	if (bShouldReleaseOwnedEngine && DebugServer != nullptr)
	{
		delete DebugServer;
		DebugServer = nullptr;
	}
#endif

	if (bShouldReleaseOwnedEngine)
	{
		UninstallJITCoordinator();
	}

	if (bShouldReleaseOwnedEngine
		&& GameThreadTLD != nullptr
		&& GameThreadTLD->primaryContext != nullptr
		&& GameThreadTLD->primaryContext->GetEngine() == Engine)
	{
		GameThreadTLD->primaryContext->Release();
		GameThreadTLD->primaryContext = nullptr;
	}

	if (bShouldReleaseOwnedEngine && Engine != nullptr)
	{
		ReleaseContextsForScriptEngine(GAngelscriptContextPool.FreeContexts, Engine);
	}

	for (asCContext* Context : GlobalContextPool)
	{
		if (Context != nullptr)
		{
			Context->Release();
		}
	}
	GlobalContextPool.Empty();
	InterfaceMethodSignatures.Empty();

	if (bShouldReleaseOwnedEngine && Engine != nullptr)
	{
		for (UClass* ClassObj : TObjectRange<UClass>())
		{
			UASClass* ASClass = Cast<UASClass>(ClassObj);
			if (ASClass == nullptr || ASClass->OwnerScriptEngine != Engine)
				continue;
			ASClass->ScriptTypePtr = nullptr;
			ASClass->OwnerScriptEngine = nullptr;
			ASClass->ConstructFunction = nullptr;

			for (TFieldIterator<UFunction> FunctionIt(ASClass, EFieldIteratorFlags::ExcludeSuper); FunctionIt; ++FunctionIt)
			{
				if (UASFunction* ScriptFunction = Cast<UASFunction>(*FunctionIt))
				{
					ScriptFunction->ScriptFunction = nullptr;
					ScriptFunction->ValidateFunction = nullptr;
				}
			}

			if (ASClass->IsRooted())
			{
				ASClass->RemoveFromRoot();
			}
			ASClass->ClearFlags(RF_Standalone);
		}
	}

	if (!bStaticJITGeneration
		&& bShouldReleaseOwnedEngine && AngelscriptPackage != nullptr)
	{
		ForEachObjectWithPackage(AngelscriptPackage, [](UObject* Obj)
		{
			if (UASStruct* Struct = Cast<UASStruct>(Obj))
			{
				Struct->ScriptType = nullptr;
				Struct->UpdateScriptType();
				if (Struct->IsRooted())
				{
					Struct->RemoveFromRoot();
				}
				Struct->ClearFlags(RF_Standalone);
			}
			else if (UDelegateFunction* DelegateFunc = Cast<UDelegateFunction>(Obj))
			{
				if (DelegateFunc->IsRooted())
				{
					DelegateFunc->RemoveFromRoot();
				}
				DelegateFunc->ClearFlags(RF_Standalone);
			}
			else if (UUserDefinedEnum* ScriptEnum = Cast<UUserDefinedEnum>(Obj))
			{
				if (ScriptEnum->IsRooted())
				{
					ScriptEnum->RemoveFromRoot();
				}
				ScriptEnum->ClearFlags(RF_Standalone);
			}
			return true;
		}, false);
	}

	// A StaticJIT generation snapshot borrows Engine-local function/type
	// coordinates and its Canonical AST leases may retain the matching Runtime
// type generation. Invalidate every AST lease while the script Engine is still
// alive, including leases reachable from external shared snapshot owners.
// Waiting for FAngelscriptEngine member destruction would release a retained
// retired-module carrier after ShutDownAndRelease(), when its function/type
// cleanup can no longer consult a valid Engine. Pointer-free snapshot rows may
// remain readable by external audit owners after this detach.
#if AS_CAN_GENERATE_JIT
	if (StaticJITGenerationSnapshot.IsValid())
	{
		StaticJITGenerationSnapshot->ReleaseEngineLocalASTLeases();
	}
	StaticJITGenerationSnapshot.Reset();
#endif

	// Engine teardown: the engine releases its own fields directly here.
	if (bShouldReleaseOwnedEngine && Engine != nullptr)
	{
		// If we are releasing during process exit, the UObject system may still purge
		// script-backed structs after this point (PurgeAllUObjectsOnExit). Mark engines
		// as released so UASStruct destruction skips running script destructors against
		// the now-freed engine instead of crashing.
		if (IsEngineExitRequested())
		{
			GAngelscriptEnginesReleasedForExit = true;
		}

		Engine->SetUserData(
			nullptr,
			GetAngelscriptRuntimeEngineOwnerUserDataType());
		FAngelscriptStaticTypeInfoRegistry::ClearForEngine(Engine);
		// Drop script-enum -> asITypeInfo* entries before AS engine release so
		// any late access in the teardown window cannot read a dangling pointer.
		AngelscriptEngineBuilderJoin_Private::ClearEngineTypeContext(Engine);
		ScriptEnumTypeLookupByName.Reset();
		Engine->ShutDownAndRelease();
	}
	Engine = nullptr;
	JITCoordinator = nullptr;
#if WITH_AS_DEBUGSERVER
	DebugServer = nullptr;
#endif

	// Clear the engine-owned type / bind / registry databases.
	// ScriptEngine->ShutDownAndRelease() above
	// has already destroyed every script function that held a userData pointer
	// to a heap-allocated FBlueprintEventSignature, so the registry can be
	// safely cleared here. Optional extension-owned process caches are not
	// owned by the core runtime shutdown path.
	if (bShouldReleaseOwnedEngine)
	{
		TypeDatabase.Reset();
		BindState.Reset();
		ToStringList.Reset();
		BindDatabase.Reset();
		StaticNames.Reset();
		StaticNamesByIndex.Reset();

		BlueprintEventSignatureRegistry.Reset();
		DocumentationState.Reset();
#if AS_CAN_GENERATE_JIT
		NativeFormState.Reset();
#endif

		if (!bStaticJITGeneration)
		{
			extern TMap<TObjectKey<UClass>, TMap<FString, TWeakObjectPtr<UFunction>>>
				GBlueprintEventsByScriptName;
			GBlueprintEventsByScriptName.Empty();

#if WITH_EDITOR
			extern void ResetCachedEditorClasses();
			ResetCachedEditorClasses();
#endif
		}

	}

	ActiveModules.Empty();
	ModulesByScriptModule.Empty();
	TransientCodeModeModules.Empty();
	AllRootPaths.Empty();
	QueuedFullReloadFiles.Empty();
	PreviouslyFailedReloadFiles.Empty();

	if (!bStaticJITGeneration
		&& bShouldReleaseOwnedEngine && bHadInitializedEngine)
	{
		SyncAmbientWorldContextFromCurrentEngine();
	}

	// Release process-wide AS packages via the refcount-protected helper.
	// Phase 4 of clone-removal eliminated SourceEngine / SourceLifetimeToken
	// / SharedState fields, so the original Clone-aware reset block is gone.
	if (bShouldReleaseOwnedEngine)
	{
		ReleaseProcessPackages();
	}
	AngelscriptPackage = nullptr;
	LifetimeToken.Reset();
	WorldContextObject = nullptr;
}

FInterfaceMethodSignature* FAngelscriptEngine::RegisterInterfaceMethodSignature(FName FunctionName)
{
	TUniquePtr<FInterfaceMethodSignature> Signature = MakeUnique<FInterfaceMethodSignature>();
	Signature->FunctionName = FunctionName;
	FInterfaceMethodSignature* RawSignature = Signature.Get();
	InterfaceMethodSignatures.Add(MoveTemp(Signature));
	return RawSignature;
}

void FAngelscriptEngine::ReleaseInterfaceMethodSignature(FInterfaceMethodSignature* Signature)
{
	if (Signature == nullptr)
	{
		return;
	}

	for (int32 Index = 0; Index < InterfaceMethodSignatures.Num(); ++Index)
	{
		if (InterfaceMethodSignatures[Index].Get() == Signature)
		{
			InterfaceMethodSignatures.RemoveAt(Index);
			return;
		}
	}
}

void FAngelscriptEngine::PreInitialize_GameThread()
{
	const bool bStaticJITGeneration = RuntimeConfig.Purpose
		== EAngelscriptEnginePurpose::StaticJITGeneration;
	/**
	 * Tell angelscript to use the appropriate allocators.
	 */
	asSetAllocScriptObjectFunction(&UASClass::AllocScriptObject, &UASClass::FinishConstructObject);
	asSetAbortConstructObjectFunction(&UASClass::AbortConstructObject);

	// A new full engine starts a fresh script-engine epoch. Dropping thread-local free
	// contexts here prevents later engine allocations from aliasing stale pooled entries.
	// A disposable generation Engine is not a new process epoch and must leave
	// contexts owned by the primary Engine untouched. Request/return already
	// filters by exact asIScriptEngine, and generation teardown removes only its
	// own entries.
	if (!bStaticJITGeneration)
	{
		ReleaseAllContextsInPool(GAngelscriptContextPool.FreeContexts);
	}

	ConfigSettings = GetMutableDefault<UAngelscriptSettings>();

#if WITH_EDITOR && ENGINE_MAJOR_VERSION >= 5
	// In editor, we need to be able to resolve object pointers to make
	// unreal's access tracking and lazy resolving work.
	asSetResolveObjectPtrFunction(&AngelscriptResolveObjectPtr);
#endif

	/**
	 * Set up angelscript engine, used to bind c++ functions
	 * and compile script modules.
	 */
	Engine = (asCScriptEngine*)asCreateScriptEngine(ANGELSCRIPT_VERSION);
	const bool bSelectedCompilerPipeline = Engine->SetCompilerPipeline(
		RuntimeConfig.bUseCanonicalStagedCompiler
			? asCOMPILER_PIPELINE_CANONICAL
			: asCOMPILER_PIPELINE_LEGACY);
	checkf(bSelectedCompilerPipeline,
		TEXT("AngelScript rejected the configured whole-Engine source compiler pipeline."));
	Engine->SetUserData(
		this,
		GetAngelscriptRuntimeEngineOwnerUserDataType());
#if AS_CAN_GENERATE_JIT
	const int IncludeJITInstructionsResult =
		Engine->SetEngineProperty(asEP_INCLUDE_JIT_INSTRUCTIONS, 1);
	checkf(IncludeJITInstructionsResult == asSUCCESS,
		TEXT("AngelScript failed to enable the bytecode entry points required by StaticJIT Providers."));
	InstallJITCoordinator();
	(void)IncludeJITInstructionsResult;
#endif

	// Set up thread local data for game thread
	GameThreadTLD = asCThreadManager::GetLocalData();

	if (bStaticJITGeneration)
	{
		// Generation observes any packages owned by the primary Runtime Engine;
		// it neither creates nor roots them and therefore has nothing shared to
		// release on teardown.
		using namespace AngelscriptEnginePackages_Private;
		AngelscriptPackage = FindPackage(nullptr, ScriptPackageName);
	}
	else
	{
		AcquireProcessPackages();
	}
}


bool FAngelscriptEngine::Initialize_AnyThread()
{
	const bool bStaticJITGeneration = RuntimeConfig.Purpose
		== EAngelscriptEnginePurpose::StaticJITGeneration;
	bSimulateCooked = RuntimeConfig.bSimulateCooked;
	bTestErrors = RuntimeConfig.bTestErrors;
	bForcePreprocessEditorCode = RuntimeConfig.bForcePreprocessEditorCode;
	bOverrideTargetPreprocessorFlags =
		RuntimeConfig.bOverrideTargetPreprocessorFlags;
	bTargetEditor = RuntimeConfig.bTargetEditor;
	bTargetEditorOnlyData = RuntimeConfig.bTargetEditorOnlyData;
	bTargetRelease = RuntimeConfig.bTargetRelease;
	bTargetTest = RuntimeConfig.bTargetTest;
	bUseEditorScripts = WITH_EDITOR
		&& ((RuntimeConfig.bIsEditor && !RuntimeConfig.bRunningCommandlet) || bForcePreprocessEditorCode)
		&& !bSimulateCooked;

	Engine->SetEngineProperty(asEP_ALLOW_UNSAFE_REFERENCES, 1);
	Engine->SetEngineProperty(asEP_USE_CHARACTER_LITERALS, 1);
	Engine->SetEngineProperty(asEP_ALLOW_MULTILINE_STRINGS, 1);
	Engine->SetEngineProperty(asEP_SCRIPT_SCANNER, 1);

	Engine->SetEngineProperty(asEP_OPTIMIZE_BYTECODE, 1);

	Engine->SetEngineProperty(asEP_AUTO_GARBAGE_COLLECT, 0);
	Engine->SetEngineProperty(asEP_ALTER_SYNTAX_NAMED_ARGS, 1);

	Engine->SetEngineProperty(asEP_DISALLOW_VALUE_ASSIGN_FOR_REF_TYPE, 1);
	Engine->SetEngineProperty(asEP_ALLOW_IMPLICIT_HANDLE_TYPES, 1);
	Engine->SetEngineProperty(asEP_REQUIRE_ENUM_SCOPE, 1);
	Engine->SetEngineProperty(asEP_ALWAYS_IMPL_DEFAULT_CONSTRUCT, 1);
	Engine->SetEngineProperty(asEP_ALWAYS_IMPL_DEFAULT_COPY, 1);
	Engine->SetEngineProperty(asEP_ALWAYS_IMPL_DEFAULT_COPY_CONSTRUCT, 1);
	Engine->SetEngineProperty(asEP_MEMBER_INIT_MODE, 0);


	Engine->SetEngineProperty(asEP_TYPECHECK_SWITCH_ENUMS, 1);

	Engine->SetEngineProperty(asEP_FLOAT_IS_FLOAT64, ConfigSettings->bScriptFloatIsFloat64 ? 1 : 0);
	Engine->SetEngineProperty(asEP_ALLOW_DOUBLE_TYPE, ConfigSettings->bDeprecateDoubleType ? 0 : 1);
	Engine->SetEngineProperty(asEP_WARN_ON_FLOAT_CONSTANTS_FOR_DOUBLES, ConfigSettings->bWarnOnFloatConstantsForDoubleValues ? 1 : 0);
	Engine->SetEngineProperty(asEP_WARN_INTEGER_DIVISION, ConfigSettings->bWarnIntegerDivision ? 1 : 0);

	Engine->SetEngineProperty(asEP_AUTOMATIC_IMPORTS, 1);

#if UE_BUILD_SHIPPING || UE_BUILD_TEST
	const bool bBuildWithoutLineCues = true;
#else
	const bool bBuildWithoutLineCues =
		bOverrideTargetPreprocessorFlags && bTargetRelease;
#endif
	if (bBuildWithoutLineCues)
	{
		Engine->SetEngineProperty(asEP_BUILD_WITHOUT_LINE_CUES, 1);
	}

	Engine->SetMessageCallback(asFUNCTION(LogAngelscriptError), 0, asCALL_CDECL);
	Engine->SetContextCallbacks(&AngelscriptRequestContext, &AngelscriptReturnContext, nullptr);

	bCollectStaticJITCompatibilityBinds =
		RuntimeConfig.bCollectStaticJITCompatibilityBinds;
	bScriptDevelopmentMode = RuntimeConfig.bIsEditor || RuntimeConfig.bDevelopmentMode;

	// Wait with the plugin script roots until we know we need them
	AllScriptRoots = DiscoverScriptRootDescriptors(/*bOnlyProjectRoot =*/ true);
	AllRootPaths.Reset(AllScriptRoots.Num());
	for (const FAngelscriptSourceRoot& ScriptRoot : AllScriptRoots)
	{
		AllRootPaths.Add(ScriptRoot.AbsolutePath);
	}

	/*
	Start the debug server that external tools can connect to.
	*/
#if WITH_AS_DEBUGSERVER
	const int32 EffectiveDebugServerPort = StartupRequest.DebugServerPort.IsSet()
		? StartupRequest.DebugServerPort.GetValue()
		: RuntimeConfig.DebugServerPort;
	if (!bStaticJITGeneration
		&& EffectiveDebugServerPort > 0
		&& (FApp::HasProjectName() || StartupRequest.DebugServerPort.IsSet()))
	{
		DebugServer = new FAngelscriptDebugServer(this, EffectiveDebugServerPort);
	}
#endif

#if WITH_AS_COVERAGE
	if (!bStaticJITGeneration)
	{
		FAngelscriptCodeCoverageExtension::EnsureAttached(*this);
	}
#endif

	// The bind database must exist on this engine before Binds.Cache is loaded. The lifecycle
	// mutates this owned instance directly so initialization never depends on ambient engine
	// resolution or accidentally writes a process fallback database.
	if (!BindDatabase.IsValid())
	{
		LLM_SCOPE_BYTAG(Angelscript);
		BindDatabase = MakeUnique<FAngelscriptBindDatabase>();
	}

#if AS_USE_BIND_DB
	{
		AS_PERF_SCOPE_STARTUP_BIND_DATABASE();
		FAngelscriptScopeTimer Timer(TEXT("load bind database"));
		BindDatabase->Load(
			GetScriptRootDirectory() / TEXT("Binds.Cache"),
			bCollectStaticJITCompatibilityBinds);
	}
#endif	
	// Construct the engine's owned databases. See Initialize() /
	// InitializeWithoutInitialCompile() for the matching short path.
	if (!TypeDatabase.IsValid())
	{
		TypeDatabase = MakeUnique<FAngelscriptTypeDatabase>();
	}
	if (!BindState.IsValid())
	{
		BindState = MakeUnique<FAngelscriptBindState>();
	}
	if (!ToStringList.IsValid())
	{
		ToStringList = MakeUnique<TArray<FToStringType>>();
	}
	if (!BindDatabase.IsValid())
	{
		LLM_SCOPE_BYTAG(Angelscript);
		BindDatabase = MakeUnique<FAngelscriptBindDatabase>();
	}
	if (!BlueprintEventSignatureRegistry.IsValid())
	{
		BlueprintEventSignatureRegistry = MakeUnique<FBlueprintEventSignatureRegistry>();
	}
	if (!DocumentationState.IsValid())
	{
		DocumentationState = MakeUnique<FAngelscriptDocumentationState>();
	}
#if AS_CAN_GENERATE_JIT
	if (!NativeFormState.IsValid())
	{
		NativeFormState = MakeUnique<FAngelscriptNativeFormState>();
	}
#endif
	//Set everything up for angelscript usage.
	{
		FAngelscriptScopeTimer Timer(TEXT("== bindings total =="));
		if (!BindScriptTypes())
		{
			return false;
		}
	}
	
#if !AS_USE_BIND_DB
	// If we aren't using the database, write it during cook
	const bool bSkipWriteBindDB = RuntimeConfig.bSkipWriteBindDB
		|| bStaticJITGeneration;
	const bool bForceWriteBindDB = RuntimeConfig.bWriteBindDB;
	if (!bStaticJITGeneration
		&& ((RuntimeConfig.bRunningCommandlet && !bSkipWriteBindDB)
			|| bForceWriteBindDB))
	{
		UE_LOG(Angelscript, Log, TEXT("Writing angelscript bind database to Binds.Cache file"));
		BindDatabase->Save(GetScriptRootDirectory() / TEXT("Binds.Cache"));
	}

#elif AS_USE_BIND_DB
	BindDatabase->Clear();
#endif

	// Cache V2 always starts from authoritative source or a validated Cache V2
	// generation. Legacy PrecompiledScript*.Cache files are never opened here.
	ReserveStaticNames(7000);

	// Setup thread local data
	if (!bStaticJITGeneration)
	{
		GameThreadTLD->primaryContext = CreateContext();
	}

	// Perform the initial compile of all script files
	InitialCompile();

#if AS_CAN_HOTRELOAD
	if (!bStaticJITGeneration)
	{
		ScriptTestHotReloadRunner =
			new FAngelscriptScriptTestHotReloadRunner();
	}
#endif

	// Use the checker thread if we want to detect hot reloads,
	// but we don't have access to the editor. In editor, the AngelscriptEditor
	// module will use the directory watcher system to detect reloads instead.
	bUseHotReloadCheckerThread = !bStaticJITGeneration
		&& bScriptDevelopmentMode
		&& !RuntimeConfig.bIsEditor
		&& PackagedRuntimeReloadMode ==
			EAngelscriptPackagedRuntimeReloadMode::Disabled;
	if (bUseHotReloadCheckerThread)
		StartHotReloadThread();

#if !UE_BUILD_SHIPPING
	if (!bStaticJITGeneration)
	{
		OnScreenMessagesHandle =
			FCoreDelegates::OnGetOnScreenMessages.AddRaw(
				this, &FAngelscriptEngine::GetOnScreenMessages);
	}
#endif
	UpdateLineCallbackState();
	return true;
}

bool FAngelscriptEngine::IsCollectingStaticJITCompatibilityBinds()
{
	if (FAngelscriptEngine* CurrentEngine = TryGetCurrentEngine())
	{
		return CurrentEngine->bCollectStaticJITCompatibilityBinds;
	}

	return false;
}

void FAngelscriptEngine::PostInitialize_GameThread()
{
	if (RuntimeConfig.Purpose == EAngelscriptEnginePurpose::StaticJITGeneration)
	{
		return;
	}
	PrimePackagedRuntimeReloadState();
	GetOnInitialCompileFinished().Broadcast();
}


asCContext* FAngelscriptEngine::CreateContext()
{
	// Create a new context
	auto* Context = (asCContext*)Engine->CreateContext();
	Context->SetExceptionCallback(asFUNCTION(LogAngelscriptException), 0, asCALL_CDECL);
#if WITH_AS_DEBUGVALUES || WITH_AS_DEBUGSERVER
	Context->SetLineCallback(AngelscriptLineCallback);
	Context->SetStackPopCallback(AngelscriptStackPopCallback);
#endif
#if WITH_EDITOR
	if (!IsRunningCommandlet())
		Context->SetLoopDetectionCallback(AngelscriptLoopDetectionCallback);
#elif !UE_BUILD_TEST && !UE_BUILD_SHIPPING
	Context->SetLoopDetectionCallback(AngelscriptLoopDetectionCallback);
#endif
	return Context;
}


#if WITH_DEV_AUTOMATION_TESTS || WITH_ANGELSCRIPT_TESTS
static FString GForcedProcessHostCaptureFailureForTesting;

void FAngelscriptEngine::SetForcedProcessHostCaptureFailureForTesting(const FString& Diagnostic)
{
	GForcedProcessHostCaptureFailureForTesting = Diagnostic;
}
#endif

bool FAngelscriptEngine::BindScriptTypes()
{
	AS_PERF_SCOPE_STARTUP_BIND_SCRIPT_TYPES();
	LLM_SCOPE_BYTAG(Angelscript);
	MALLOCLEAK_SCOPED_CONTEXT(TEXT("Angelscript/BindScriptTypes"));

	#if WITH_DEV_AUTOMATION_TESTS || WITH_ANGELSCRIPT_TESTS
	FAngelscriptBindExecutionObservation::BeginBindScriptTypesTiming();
	FAngelscriptEnumTableBaselineProbe::Reset();
	ON_SCOPE_EXIT
	{
		FAngelscriptBindExecutionObservation::EndBindScriptTypesTiming();
		FAngelscriptEnumTableBaselineProbe::MaybeAutoDump();
	};
	#endif

	FString HostDiagnostic;
#if WITH_DEV_AUTOMATION_TESTS || WITH_ANGELSCRIPT_TESTS
	if (!GForcedProcessHostCaptureFailureForTesting.IsEmpty())
	{
		UE_LOG(
			Angelscript,
			Error,
			TEXT("Process host capture failed: %s"),
			*GForcedProcessHostCaptureFailureForTesting);
		return false;
	}
#endif
	if (!FAngelscriptBind::EnsureSharedDefinitionsCollection(HostDiagnostic))
	{
		UE_LOG(Angelscript, Error, TEXT("Process host capture failed: %s"), *HostDiagnostic);
		return false;
	}

	const UE::Angelscript::Private::FAngelscriptBindCollection* Host =
		FAngelscriptBind::GetSharedDefinitionsCollection();
	const asCDefinitions* Graph = Host ? Host->GetSharedDefinitions() : nullptr;
	if (!Graph || Graph->GetState() != asEDefinitionState::Frozen)
	{
		UE_LOG(Angelscript, Error, TEXT("Process host capture failed: host graph is not frozen."));
		return false;
	}

	const asERegistrationResult Injected = InjectDefinitions(*Graph);
	if (Injected != asERegistrationResult::Succeeded
		&& Injected != asERegistrationResult::AlreadyRegistered)
	{
		UE_LOG(Angelscript, Error, TEXT("Could not inject the retained HostProcess graph."));
		return false;
	}

	// Non-type Host effects are copied into each context,never shared as mutable state.
	if (FAngelscriptBindState* TargetState = GetBindState())
	{
		TargetState->SkipBindNames = Host->GetHostSkipFunctionNames();
		TargetState->SkipBindClasses = Host->GetHostSkipClasses();
		SeedHostClassFunctionBindings(*TargetState, *Host);
	}

	// HostProcess inject does not replay Bind_BlueprintType TypeDatabase
	// adapters. Preprocess ResolveSuperClass still looks up UObject there.
	if (FAngelscriptTypeDatabase* SeedDatabase = GetTypeDatabase())
	{
		AngelscriptEngineHostTypes_Private::SeedHostScriptObjectType(*SeedDatabase, Graph->FindType("UObject") != nullptr);
		if (FAngelscriptBindDatabase* RuntimeBindDatabase = GetBindDatabase())
		{
			PrepareRuntimeUObjectTypeAdapters(*SeedDatabase, *RuntimeBindDatabase, *Graph);
            PrepareRuntimeScriptEnumTypeAdapter(*SeedDatabase,*RuntimeBindDatabase);
            PrepareRuntimeScriptStructTypeAdapter(*SeedDatabase,*RuntimeBindDatabase);
			for (const TObjectPtr<UScriptStruct>& Struct : Host->GetHostStructTypes())
			{
				const FString Name = Struct->GetStructCPPName();
				if (SeedDatabase->TypesByAngelscriptName.Contains(Name)) continue;
				auto Type = MakeShared<FUStructType>(Struct, Name, *RuntimeBindDatabase);
				Type->ScriptTypeInfo = Engine->GetTypeInfoByName(TCHAR_TO_UTF8(*Name));
				if (!Type->ScriptTypeInfo) return false;
				FAngelscriptType::Register(*SeedDatabase, Type);
			}
			for (asCTypeInfo* Info : Graph->GetTypes())
			{
				if ((Info->GetFlags() & asOBJ_ENUM) == 0) continue;
				UEnum* Enum = static_cast<UEnum*>(Info->GetUserData());
				if (!Enum) continue;
				if (!SeedDatabase->TypesByAngelscriptName.Contains(Enum->GetName()))
					FAngelscriptType::Register(*SeedDatabase, MakeShared<FEnumType>(Enum, *RuntimeBindDatabase));
				RuntimeBindDatabase->BoundEnums.AddUnique(Enum);
				GetScriptEnumTypeLookup().Add(*Enum->GetName(), Info);
			}
		}
		if (FAngelscriptBindDatabase* SeedBindDatabase = GetBindDatabase())
		{
			AngelscriptEngineHostTypes_Private::SeedHostScriptDelegateTypes(*SeedDatabase, *SeedBindDatabase);
		}
		if (!SeedDatabase->TypesByAngelscriptName.Contains(TEXT("int")))
		{
			FAngelscriptType::Register(*SeedDatabase, MakeShared<FIntType>());
		}
		// SDK graph injection does not populate UE property adapters. Install the
		// captured native adapters in this context's own mutable lookup tables.
		for (const auto& Entry : Host->GetHostTypeAdapters())
		{
			if (!SeedDatabase->TypesByAngelscriptName.Contains(Entry.Key))
				FAngelscriptType::Register(*SeedDatabase, Entry.Value);
			if (asIStringFactory* Factory = Entry.Value->GetStringFactory())
				if (Engine->RegisterStringFactory(TCHAR_TO_UTF8(*Entry.Key), Factory) < 0) return false;
		}
		PrepareRuntimePrimitiveTypeAdapters(*SeedDatabase, Engine->GetEngineProperty(asEP_FLOAT_IS_FLOAT64) != 0);
	}
	return true;
}


bool HasAngelscriptGameWorld()
{
	for(const FWorldContext& Context : GEngine->GetWorldContexts())
	{
		// Context.World() can be null when running with auto login in PIE
		if(Context.World() != nullptr && Context.World()->IsGameWorld())
		{
			return true;
		}
	}
	return false;
}

static bool ShouldActivateJITCoordinator(const FAngelscriptJITCoordinatorConfig& Config)
{
	if (Config.ExecutionMode == EAngelscriptJITExecutionMode::VMOnly)
	{
		return false;
	}
	if (Config.ExecutionMode == EAngelscriptJITExecutionMode::RuntimeOnly
		|| Config.ExecutionMode == EAngelscriptJITExecutionMode::StaticAOTOnly)
	{
		return true;
	}
	// Auto mode: activate if any Runtime JIT backend/injected factory is configured
	if (Config.RuntimeBackendId.IsValid() || !Config.InjectedFactories.IsEmpty())
	{
		return true;
	}
	return false;
}

void FAngelscriptEngine::InstallJITCoordinator()
{
#if AS_CAN_GENERATE_JIT
	if (Engine == nullptr)
	{
		return;
	}
	if (!JITCVarListenerHandle.IsValid())
	{
		JITCVarListenerHandle = FAngelscriptJITConfiguration::RegisterCVarChangeListener(
			FSimpleDelegate::CreateLambda([this]()
			{
				ReconfigureJITFromCurrentCVars();
			}));
	}
	if (JITCoordinator != nullptr)
	{
		return;
	}
	const FAngelscriptJITCoordinatorConfig CoordinatorConfig =
		FAngelscriptJITConfiguration::ResolveEffectiveConfig(RuntimeConfig);
	if (!ShouldActivateJITCoordinator(CoordinatorConfig))
	{
		return;
	}
	JITCoordinator = new FAngelscriptJITCoordinator(Engine, CoordinatorConfig);
	const int SetJITCompilerResult = Engine->SetJITCompiler(JITCoordinator);
	checkf(SetJITCompilerResult == asSUCCESS,
		TEXT("AngelScript failed to install its Engine-local JIT Coordinator."));
	(void)SetJITCompilerResult;
#endif
}

void FAngelscriptEngine::UninstallJITCoordinator()
{
#if AS_CAN_GENERATE_JIT
	if (JITCVarListenerHandle.IsValid())
	{
		FAngelscriptJITConfiguration::UnregisterCVarChangeListener(JITCVarListenerHandle);
		JITCVarListenerHandle.Reset();
	}
	if (JITCoordinator != nullptr)
	{
		JITCoordinator->Shutdown();
		delete JITCoordinator;
		JITCoordinator = nullptr;
	}
#endif
}

bool FAngelscriptEngine::ReconfigureJIT(const FAngelscriptJITCoordinatorConfig& NewConfig)
{
#if AS_CAN_GENERATE_JIT
	if (Engine == nullptr)
	{
		return false;
	}
	if (JITCoordinator == nullptr)
	{
		if (!ShouldActivateJITCoordinator(NewConfig))
		{
			return true;
		}
		JITCoordinator = new FAngelscriptJITCoordinator(Engine, NewConfig);
		const int SetJITCompilerResult = Engine->SetJITCompiler(JITCoordinator);
		checkf(SetJITCompilerResult == asSUCCESS,
			TEXT("AngelScript failed to install its Engine-local JIT Coordinator."));
		(void)SetJITCompilerResult;
		JITCoordinator->ProcessRuntimeSafePoint(*this);
		return true;
	}
	return JITCoordinator->Reconfigure(NewConfig, *this);
#else
	(void)NewConfig;
	return false;
#endif
}

bool FAngelscriptEngine::ReconfigureJITFromCurrentCVars()
{
#if AS_CAN_GENERATE_JIT
	if (Engine == nullptr)
	{
		return false;
	}
	const FAngelscriptJITCoordinatorConfig Effective =
		FAngelscriptJITConfiguration::ResolveEffectiveConfig(RuntimeConfig);
	return ReconfigureJIT(Effective);
#else
	return false;
#endif
}


TSharedPtr<struct FAngelscriptModuleDesc> FAngelscriptEngine::GetModule(asIScriptModule* Module)
{
	TSharedPtr<struct FAngelscriptModuleDesc>* FoundModule = ModulesByScriptModule.Find(Module);
	if (FoundModule == nullptr)
		return nullptr;
	return *FoundModule;
}

TSharedPtr<FAngelscriptModuleDesc> FAngelscriptEngine::GetModuleForFunction(const asIScriptFunction* Function) const
{
	if (Function == nullptr || Function->GetEngine() != Engine)
		return nullptr;

	// Detached compiled functions need not have the legacy module field set.
	// Match exact published metadata identities, never a name in another owner.
	for (const auto& Entry : ActiveModules)
	{
		const auto& Module = Entry.Value;
		if (Module->ScriptModule != nullptr)
		{
			for (asUINT Index = 0; Index < Module->ScriptModule->GetFunctionCount(); ++Index)
			{
				if (Module->ScriptModule->GetFunctionByIndex(Index) == Function)
					return Module;
			}
		}
		for (const auto& Class : Module->Classes)
		{
			for (const auto& Method : Class->Methods)
			{
				if (Method->ScriptFunction == Function)
					return Module;
			}
		}
	}
	return nullptr;
}

TSharedPtr<FAngelscriptModuleDesc> FAngelscriptEngine::GetModuleByModuleName(const FString& ModuleName)
{
	auto ModulePtr = GetModule(ModuleName);
	if (ModulePtr.IsValid())
	{
		return ModulePtr;
	}

	return TSharedPtr<struct FAngelscriptModuleDesc>();
}

TSharedPtr<struct FAngelscriptModuleDesc> FAngelscriptEngine::GetModuleByFilenameOrModuleName(const FString& Filename, const FString& ModuleName)
{
	auto Module = GetModuleByFilename(Filename);
	if (Module.IsValid())
	{
		return Module;
	}

	return GetModuleByModuleName(ModuleName);
}

TSharedPtr<struct FAngelscriptModuleDesc> FAngelscriptEngine::GetModuleByFilename(const FString& Filename)
{
	for (const TPair<FString, TSharedRef<FAngelscriptModuleDesc>>& It : ActiveModules)
	{
		const TSharedRef<FAngelscriptModuleDesc>& Module = It.Value;
		for (const FAngelscriptModuleDesc::FCodeSection& Section : Module->Code)
		{
			if (Section.AbsoluteFilename.Equals(Filename, ESearchCase::IgnoreCase))
			{
				return Module;
			}
		}
	}

	for (auto RootDir : AllRootPaths)
	{
		RootDir += TEXT("/"); // Needed for MakePathRelativeTo to work

		FString ModuleName = Filename;
		MakePathRelativeTo_IgnoreCase(ModuleName, *RootDir);
		ModuleName = ModuleName.Replace(TEXT(".as"), TEXT("")).Replace(TEXT("/"), TEXT("."));

		auto ModulePtr = GetModule(ModuleName);
		if (ModulePtr.IsValid())
		{
			return ModulePtr;
		}
	}

	return TSharedPtr<struct FAngelscriptModuleDesc>();
}


void* FAngelscriptEngine::GetCurrentFunctionUserDataPtr()
{
	if (void* Auxiliary = asCThreadManager::GetLocalData()->activeNativeCallAuxiliary) return Auxiliary;
	auto* Function = (asCScriptFunction*)asGetActiveFunction();
	return Function ? Function->userData : nullptr;
}

asITypeInfo* FAngelscriptEngine::GetCurrentFunctionObjectType()
{
	auto* Function = (asCScriptFunction*)asGetActiveFunction();
	if (Function == nullptr)
		return nullptr;
	return Function->GetObjectType();
}

asCContext* FAngelscriptEngine::GetCurrentScriptContext()
{
	return (asCContext*)asGetActiveContext();
}

asCContext* FAngelscriptEngine::GetPreviousScriptContext()
{
	auto* tld = asCThreadManager::GetLocalData();
	if (tld->activeContext != nullptr)
		return tld->activeContext;

	auto* Execution = tld->activeExecution;
	while (Execution != nullptr)
	{
		if (Execution->prevContext != nullptr)
			return Execution->prevContext;
		Execution = Execution->prevExecution;
	}

	return nullptr;
}

bool FAngelscriptEngine::IsOutdated(asIScriptFunction* Function)
{
	// Outdated functions will have a null module set,
	// since the module has been discarded.
	return static_cast<asCScriptFunction*>(Function)->module == nullptr;
}

void FAngelscriptEngine::SetOutdated(asIScriptModule* OldModule)
{
}

TSharedPtr<FAngelscriptClassDesc> FAngelscriptEngine::GetClass(const FString& ClassName, TSharedPtr<FAngelscriptModuleDesc>* FoundInModule)
{
#if AS_CAN_HOTRELOAD
	if (ActiveClassesByName.Num() != 0)
	{
		auto* FoundEntry = ActiveClassesByName.Find(ClassName);
		if (FoundEntry != nullptr)
		{
			if (FoundInModule != nullptr)
				*FoundInModule = FoundEntry->Key;
			return FoundEntry->Value;
		}
		else
		{
			return nullptr;
		}
	}
#endif

	for (auto ModulePair : ActiveModules)
	{
		auto Module = ModulePair.Value;
		for (auto Class : Module->Classes)
		{
			if(Class->ClassName == ClassName)
			{
				if (FoundInModule != nullptr)
					*FoundInModule = Module;
				return Class;
			}
		}
	}

	if (FoundInModule != nullptr)
		*FoundInModule = nullptr;
	return nullptr;
}

TSharedPtr<FAngelscriptEnumDesc> FAngelscriptEngine::GetEnum(const FString& EnumName, TSharedPtr<FAngelscriptModuleDesc>* FoundInModule)
{
#if AS_CAN_HOTRELOAD
	if (ActiveEnumsByName.Num() != 0)
	{
		auto* FoundEntry = ActiveEnumsByName.Find(EnumName);
		if (FoundEntry != nullptr)
		{
			if (FoundInModule != nullptr)
				*FoundInModule = FoundEntry->Key;
			return FoundEntry->Value;
		}
		else
		{
			return nullptr;
		}
	}
#endif

	for (auto ModulePair : ActiveModules)
	{
		auto Module = ModulePair.Value;
		for (auto EnumDesc : Module->Enums)
		{
			if(EnumDesc->EnumName == EnumName)
			{
				if (FoundInModule != nullptr)
					*FoundInModule = Module;
				return EnumDesc;
			}
		}
	}

	if (FoundInModule != nullptr)
		*FoundInModule = nullptr;
	return nullptr;
}

TSharedPtr<FAngelscriptDelegateDesc> FAngelscriptEngine::GetDelegate(const FString& DelegateName, TSharedPtr<FAngelscriptModuleDesc>* FoundInModule)
{
#if AS_CAN_HOTRELOAD
	if (ActiveDelegatesByName.Num() != 0)
	{
		auto* FoundEntry = ActiveDelegatesByName.Find(DelegateName);
		if (FoundEntry != nullptr)
		{
			if (FoundInModule != nullptr)
				*FoundInModule = FoundEntry->Key;
			return FoundEntry->Value;
		}
		else
		{
			return nullptr;
		}
	}
#endif

	for (auto ModulePair : ActiveModules)
	{
		auto Module = ModulePair.Value;
		for (auto DelegateDesc : Module->Delegates)
		{
			if(DelegateDesc->DelegateName == DelegateName)
			{
				if (FoundInModule != nullptr)
					*FoundInModule = Module;
				return DelegateDesc;
			}
		}
	}

	if (FoundInModule != nullptr)
		*FoundInModule = nullptr;
	return nullptr;
}

bool FAngelscriptFunctionDesc::SignatureMatches(TSharedPtr<FAngelscriptFunctionDesc> OtherFunction, bool bCheckNames) const
{
	if (ReturnType != OtherFunction->ReturnType)
		return false;
	
	return ParametersMatches(OtherFunction, bCheckNames);
}
bool FAngelscriptFunctionDesc::ParametersMatches(TSharedPtr<FAngelscriptFunctionDesc> OtherFunction, bool bCheckNames) const
{
	if (Arguments.Num() != OtherFunction->Arguments.Num())
		return false;

	for (int32 i = 0, ArgCount = Arguments.Num(); i < ArgCount; ++i)
	{
		if (!Arguments[i].IsDefinitionEquivalent(OtherFunction->Arguments[i]))
			return false;
		if (bCheckNames && Arguments[i].ArgumentName != OtherFunction->Arguments[i].ArgumentName)
			return false;
	}

	return true;
}

void FAngelscriptEngine::Throw(const ANSICHAR* Exception)
{
	auto* tld = asCThreadManager::GetLocalData();
	if (tld->activeExecution != nullptr)
	{
		FStaticJITFunction::SetExternalException(
			*tld->activeExecution, Exception);
	}
	else if (tld->activeContext != nullptr)
	{
		tld->activeContext->SetException(Exception);
	}
}


UStruct* FAngelscriptEngine::GetUnrealStructFromAngelscriptTypeId(int TypeId)
{
	auto* TypeInfo = (asCTypeInfo*)Engine->GetTypeInfoById(TypeId);
	if (TypeInfo == nullptr)
		return nullptr;
	if (TypeInfo->GetSubTypeCount() != 0)
		return nullptr;
	void* UserData = (void*)TypeInfo->plainUserData;
	if (UserData == FAngelscriptType::TAG_UserData_Delegate)
		return nullptr;
	if (UserData == FAngelscriptType::TAG_UserData_Multicast_Delegate)
		return nullptr;
	if (UserData != nullptr && Cast<UDelegateFunction>((UObject*)UserData) != nullptr)
		return nullptr;
	if ((TypeInfo->flags & asOBJ_ENUM) != 0)
		return nullptr;
	return (UStruct*)UserData;
}

#if AS_PRINT_STATS
FAngelscriptScopeTimer::FAngelscriptScopeTimer(const TCHAR* InName)
	: StartTime(FPlatformTime::Seconds())
	, Name(InName)
{
}

FAngelscriptScopeTimer::~FAngelscriptScopeTimer()
{
	double EndTime = FPlatformTime::Seconds();
	OutputTime(*Name, EndTime - StartTime);
}

void FAngelscriptScopeTimer::OutputTime(const TCHAR* Name, double Time)
{
	UE_LOG(Angelscript, Log, TEXT("%s took %.3f ms"), Name, Time * 1000);
}
#endif
#if AS_PRINT_STATS && AS_PRECOMPILED_STATS
FAngelscriptScopeTotalTimer::FAngelscriptScopeTotalTimer(double& TotalTime)
	: Timer(&TotalTime)
	, StartTime(FPlatformTime::Seconds())
{
}

FAngelscriptScopeTotalTimer::~FAngelscriptScopeTotalTimer()
{
	double EndTime = FPlatformTime::Seconds();
	*Timer += (EndTime - StartTime);
}
#endif


ANGELSCRIPTRUNTIME_API double asStringScanDouble(const char *string)
{
	return FCStringAnsi::Atod(string);
}

ANGELSCRIPTRUNTIME_API float asStringScanFloat(const char *string)
{
	return FCStringAnsi::Atof(string);
}

static bool asStringEquals(const asCString& ASString, const FString& UnrealString)
{
	int32 Length = UnrealString.Len();
	if (Length != ASString.GetLength())
		return false;

	const auto* APtr = ASString.AddressOf();
	const auto* BPtr = *UnrealString;

	for (int32 i = 0; i < Length; ++i)
	{
		if (APtr[i] != BPtr[i])
			return false;
	}

	return true;
}

TSharedPtr<FAngelscriptPropertyDesc> FAngelscriptClassDesc::GetProperty(asCString& PropName)
{
	int32 Length = PropName.GetLength();
	for (auto PropDesc : Properties)
	{
		if (asStringEquals(PropName, PropDesc->PropertyName))
			return PropDesc;
	}

	return nullptr;
}
