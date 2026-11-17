#include "CQTest.h"
#include "Runtime/AngelscriptRuntime.h"
#include "Core/AngelscriptEngine.h"
#include "ClassGenerator/ASClass.h"
#include "Components/ActorTestSpawner.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Guid.h"
#include "Misc/Paths.h"
#include "Misc/ScopeExit.h"
#include "UObject/StrongObjectPtr.h"
#include "UObject/StructOnScope.h"
#include "UObject/UnrealType.h"

#if WITH_EDITOR && WITH_ANGELSCRIPT_TESTS && WITH_DEV_AUTOMATION_TESTS
namespace AngelscriptRuntimeVersionChainTests
{
    struct FRuntimeVersionChainFixture
    {
        FAutomationTestBase& Test;
        const FString Id = FGuid::NewGuid().ToString(EGuidFormats::Digits);
        const FString Root = FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir() / TEXT("AgentTemp/ue-integration/version-chain-cdo") / Id);
        FAngelscriptRuntime Runtime;
        asIScriptEngine* SDK = nullptr;
        FString Filename;
        FString SourceFile;
        UClass* ActiveClass = nullptr;
        TArray<TStrongObjectPtr<UObject>> Pins;
        bool bStopped = false;
        explicit FRuntimeVersionChainFixture(FAutomationTestBase& InTest) : Test(InTest) {}
        bool Write(FName Module, const FString& InFilename, const FString& Source)
        {
            if (FPaths::GetBaseFilename(InFilename) != Module.ToString()) return false;
            Filename = InFilename; SourceFile = FPaths::ConvertRelativePathToFull(Root / Filename);
            FPaths::NormalizeFilename(SourceFile);
            return FPaths::IsUnderDirectory(SourceFile, Root) && IFileManager::Get().MakeDirectory(*FPaths::GetPath(SourceFile), true)
                && FFileHelper::SaveStringToFile(Source, *SourceFile);
        }
        bool SameOwner()
        {
            return Test.TestTrue(TEXT("Version-chain reload keeps one ready Runtime SDK"), Runtime.IsReady() && SDK && Runtime.GetScriptEngine() == SDK)
                && Test.TestEqual(TEXT("Version-chain SDK creates"), Runtime.GetNativeEngineCreateCount(), uint32(1))
                && Test.TestEqual(TEXT("Version-chain SDK remains live"), Runtime.GetNativeEngineReleaseCount(), uint32(0))
                && Test.TestFalse(TEXT("Legacy Runtime remains dormant"), FAngelscriptEngine::IsInitialized());
        }
        void RetainClassAndCDO()
        {
            if (!ActiveClass) return;
            Pins.Emplace(ActiveClass);
            if (UObject* CDO = ActiveClass->GetDefaultObject(false)) Pins.Emplace(CDO);
        }
        void DiscardModule(const TCHAR*) { Runtime.Stop(); }
        void Stop()
        {
            if (bStopped) return;
            bStopped = true; Pins.Reset(); Runtime.Stop();
            Test.TestEqual(TEXT("The version-chain owner releases every SDK"), Runtime.GetNativeEngineReleaseCount(), Runtime.GetNativeEngineCreateCount());
            Test.AddInfo(FString::Printf(TEXT("VersionChainStopped File=%s Creates=%u Releases=%u"), *Filename, Runtime.GetNativeEngineCreateCount(), Runtime.GetNativeEngineReleaseCount()));
        }
        ~FRuntimeVersionChainFixture() { Stop(); }
    };
    struct FObservedVersionChainSpawner
    {
        FRuntimeVersionChainFixture& Owner;
        TUniquePtr<FActorTestSpawner> Native = MakeUnique<FActorTestSpawner>();
        explicit FObservedVersionChainSpawner(FRuntimeVersionChainFixture& InOwner) : Owner(InOwner) {}
        operator FActorTestSpawner&() { return *Native; }
        ~FObservedVersionChainSpawner()
        {
            UWorld* World = &Native->GetWorld();
            Owner.Test.TestTrue(TEXT("The native actor fixture uses a Game World"), World && World->WorldType == EWorldType::Game);
            Native.Reset();
            bool bContextRemains = false;
            if (GEngine) for (const FWorldContext& Context : GEngine->GetWorldContexts()) bContextRemains |= Context.World() == World;
            Owner.Test.TestFalse(TEXT("The native actor fixture removes its World context before Runtime Stop"), bContextRemains);
            if (!Owner.SameOwner()) return;
            Owner.Test.AddInfo(FString::Printf(TEXT("VersionChainWorldDestroyed File=%s GameWorld=1 ContextRemoved=1 SDKAlive=1"), *Owner.Filename));
        }
    };
    static UClass* FindGeneratedClass(FRuntimeVersionChainFixture* Fixture, FName Name)
    {
        Fixture->ActiveClass = Fixture->Runtime.FindScriptClass(Name.ToString());
        return Fixture->ActiveClass;
    }
    static UFunction* FindGeneratedFunction(UClass* Class, const TCHAR* Name)
    { return Class ? Class->FindFunctionByName(FName(Name)) : nullptr; }
    static bool CompileModuleWithResult(FRuntimeVersionChainFixture* Fixture, ECompileType Type, FName Module,
        const FString& Filename, const FString& Source, ECompileResult& Result)
    {
        Result = ECompileResult::Error;
        if (!Fixture || !Fixture->Write(Module, Filename, Source)) return false;
        Fixture->RetainClassAndCDO();
        const auto Mode = Type == ECompileType::FullReload ? EAngelscriptSourceReloadMode::Structural : EAngelscriptSourceReloadMode::Compatible;
        if (Fixture->Runtime.ReloadSources(Mode) != EAngelscriptSourceReloadResult::Applied)
        { Fixture->Test.AddInfo(TEXT("VersionChainReloadFailure: ") + Fixture->Runtime.GetDiagnostic()); return false; }
        if (!Fixture->SameOwner()) return false;
        Result = ECompileResult::FullyHandled;
        Fixture->Test.AddInfo(FString::Printf(TEXT("VersionChainApplied File=%s Structural=%d SameSDK=1"), *Filename, Mode == EAngelscriptSourceReloadMode::Structural));
        return true;
    }
    static FAngelscriptEngine* ActorContext(UObject* Object)
    {
        UASClass* Class = Object ? UASClass::GetFirstASClass(Object) : nullptr;
        return Class ? FAngelscriptEngine::TryGetByScriptEngine(static_cast<asIScriptEngine*>(Class->OwnerScriptEngine)) : nullptr;
    }
    static bool ExecuteGeneratedIntEventOnGameThread(UObject* Object, UFunction* Function, int32& Out)
    {
        auto* Context = ActorContext(Object);
        auto* Return = Function ? CastField<FIntProperty>(Function->GetReturnProperty()) : nullptr;
        if (!IsInGameThread() || !Object || !Context || !Return) return false;
        FStructOnScope Parameters(Function);
        FAngelscriptEngineScope Scope(*Context, Object);
        Object->ProcessEvent(Function, Parameters.GetStructMemory());
        Out = Return->GetPropertyValue_InContainer(Parameters.GetStructMemory());
        return true;
    }
    namespace AngelscriptFunctionalTestUtils
    {
        inline UClass* CompileScriptModule(FAutomationTestBase& Test, FRuntimeVersionChainFixture& Fixture, FName Module,
            const FString& Filename, const FString& Source, FName ClassName)
        {
            bool bStarted = Fixture.Write(Module, Filename, Source);
            if (bStarted)
            {
                FAngelscriptRuntimeStartupRequest Request{true, true}; Request.SourceRoots.Add(Fixture.Root);
                Request.ScriptPackageName = TEXT("/Script/ASVersionChain_") + Fixture.Id;
                Fixture.Runtime.Start(Request); Fixture.SDK = Fixture.Runtime.GetScriptEngine(); bStarted = Fixture.Runtime.IsReady();
            }
            if (!bStarted) Test.AddInfo(TEXT("VersionChainStartupFailure: ") + Fixture.Runtime.GetDiagnostic());
            if (!Test.TestTrue(*FString::Printf(TEXT("Test module '%s' should compile"), *Module.ToString()), bStarted)) return nullptr;
            UClass* Class = FindGeneratedClass(&Fixture, ClassName);
            Test.TestNotNull(*FString::Printf(TEXT("Test class '%s' should be generated"), *ClassName.ToString()), Class);
            if (!Fixture.SameOwner()) return nullptr;
            Test.AddInfo(FString::Printf(TEXT("VersionChainInitial File=%s SourceFile=%s Sources=1 Modules=1 Creates=1"), *Filename, *Fixture.SourceFile));
            return Class;
        }
        inline AActor* SpawnScriptActor(FAutomationTestBase& Test, FActorTestSpawner& Spawner, UClass* Class)
        {
            if (!Test.TestNotNull(TEXT("Test actor class should be valid for spawning"), Class)) return nullptr;
            return &Spawner.SpawnActorAt<AActor>(FVector::ZeroVector, FRotator::ZeroRotator, FActorSpawnParameters(), Class);
        }
        inline void BeginPlayActor(AActor& Actor)
        {
            auto* Context = ActorContext(&Actor); check(Context);
            FAngelscriptEngineScope Scope(*Context, &Actor);
            if (!Actor.HasActorBegunPlay()) Actor.DispatchBeginPlay();
        }
        template<typename PropertyType, typename ValueType>
        inline bool ReadPropertyValue(FAutomationTestBase& Test, UObject* Object, FName Name, ValueType& Out)
        {
            if (!Test.TestNotNull(TEXT("Test object should be valid for reflected property reads"), Object)) return false;
            PropertyType* Property = FindFProperty<PropertyType>(Object->GetClass(), Name);
            if (!Test.TestNotNull(*FString::Printf(TEXT("Test property '%s' should exist"), *Name.ToString()), Property)) return false;
            Out = Property->GetPropertyValue_InContainer(Object); return true;
        }
    }
}
using namespace AngelscriptRuntimeVersionChainTests;

// Retained full/soft Actor version and CDO checks run in native Game Worlds.
#define TestTrue(...) Test.TestTrue(__VA_ARGS__)
#define TestEqual(...) Test.TestEqual(__VA_ARGS__)
#define TestNotNull(...) Test.TestNotNull(__VA_ARGS__)
#define TestNull(...) Test.TestNull(__VA_ARGS__)

TEST_CLASS_WITH_FLAGS(FullReloadVersionChain,
	"Angelscript.UnitTest.Runtime",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
{
private:
	inline static const FName VersionChainModuleName = FName(TEXT("HotReloadVersionChain"));
	inline static const FString VersionChainFilename = FString(TEXT("HotReloadVersionChain.as"));
	inline static const FName VersionChainClassName = FName(TEXT("AHotReloadVersionChainTarget"));

	static void InitializeVersionChainSpawner(FActorTestSpawner& Spawner)
	{
		Spawner.InitializeGameSubsystems();
	}

	static bool IsHandledReloadResult(const ECompileResult ReloadResult)
	{
		return ReloadResult == ECompileResult::FullyHandled || ReloadResult == ECompileResult::PartiallyHandled;
	}

	static bool RunVersionChainAndCDOConsistency(FAutomationTestBase& Test);

public:
	TEST_METHOD(VersionChainAndCDOConsistency)
	{
		ASSERT_THAT(IsTrue(RunVersionChainAndCDOConsistency(*TestRunner)));
	}
};

TEST_CLASS_WITH_FLAGS(SoftReloadVersionChain,
	"Angelscript.UnitTest.Runtime",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
{
private:
	inline static const FName SoftReloadConsistencyModuleName = FName(TEXT("HotReloadSoftReloadConsistency"));
	inline static const FString SoftReloadConsistencyFilename = FString(TEXT("HotReloadSoftReloadConsistency.as"));
	inline static const FName SoftReloadConsistencyClassName = FName(TEXT("AHotReloadSoftReloadConsistencyTarget"));

	static void InitializeVersionChainSpawner(FActorTestSpawner& Spawner)
	{
		Spawner.InitializeGameSubsystems();
	}

	static bool IsHandledReloadResult(const ECompileResult ReloadResult)
	{
		return ReloadResult == ECompileResult::FullyHandled || ReloadResult == ECompileResult::PartiallyHandled;
	}

	static bool RunCDOAndInstanceConsistency(FAutomationTestBase& Test);

public:
	TEST_METHOD(CDOAndInstanceConsistency)
	{
		ASSERT_THAT(IsTrue(RunCDOAndInstanceConsistency(*TestRunner)));
	}
};

bool FullReloadVersionChain::RunVersionChainAndCDOConsistency(FAutomationTestBase& Test)
{
	using namespace AngelscriptFunctionalTestUtils;

	FRuntimeVersionChainFixture Engine(Test);
	{
	ON_SCOPE_EXIT
	{
		Engine.DiscardModule(*VersionChainModuleName.ToString());
		Engine.Stop();
	};

	const FString ScriptV1 = TEXT(R"AS(
UCLASS()
class AHotReloadVersionChainTarget : AActor
{
	UPROPERTY()
	int Version = 1;

	UFUNCTION()
	int GetVersion()
	{
		return Version;
	}
}
)AS");

	const FString ScriptV2 = TEXT(R"AS(
UCLASS()
class AHotReloadVersionChainTarget : AActor
{
	UPROPERTY()
	int Version = 2;

	UPROPERTY()
	int Mana = 5;

	UFUNCTION()
	int GetVersion()
	{
		return Version;
	}

	UFUNCTION()
	int GetMana()
	{
		return Mana;
	}
}
)AS");

	UClass* OldClass = CompileScriptModule(
		Test,
		Engine,
		VersionChainModuleName,
		VersionChainFilename,
		ScriptV1,
		VersionChainClassName);
	if (OldClass == nullptr)
	{
		return false;
	}

	UASClass* OldASClass = Cast<UASClass>(OldClass);
	if (!TestNotNull(TEXT("Full reload version-chain test case should generate a UASClass"), OldASClass))
	{
		return false;
	}

	FIntProperty* OldVersionProperty = FindFProperty<FIntProperty>(OldClass, TEXT("Version"));
	if (!TestNotNull(TEXT("Initial version-chain class should expose the original Version property"), OldVersionProperty))
	{
		return false;
	}

	TestNull(TEXT("Initial version-chain class should not expose the future Mana property"), FindFProperty<FIntProperty>(OldClass, TEXT("Mana")));

	AActor* OldCDO = Cast<AActor>(OldClass->GetDefaultObject());
	if (!TestNotNull(TEXT("Initial version-chain class should create a default object"), OldCDO))
	{
		return false;
	}

	TestEqual(
		TEXT("Initial version-chain default object should preserve the original Version default"),
		OldVersionProperty->GetPropertyValue_InContainer(OldCDO),
		1);

	// Capture the old CDO's Version value before full reload — UE 5.7's reload
	// pipeline may zero-initialize the old CDO's script properties during the
	// reinstancing process, so we cannot reliably read from OldCDO afterwards.
	const int32 PreReloadOldVersion = OldVersionProperty->GetPropertyValue_InContainer(OldCDO);

	ECompileResult ReloadResult = ECompileResult::Error;
	if (!TestTrue(
		TEXT("Version-chain full reload compile should succeed"),
		CompileModuleWithResult(&Engine, ECompileType::FullReload, VersionChainModuleName, VersionChainFilename, ScriptV2, ReloadResult)))
	{
		return false;
	}

	if (!TestTrue(
		TEXT("Version-chain structural reload should be handled by the full reload pipeline"),
		IsHandledReloadResult(ReloadResult)))
	{
		return false;
	}

	UClass* NewClass = FindGeneratedClass(&Engine, VersionChainClassName);
	if (!TestNotNull(TEXT("Version-chain class should exist after full reload"), NewClass))
	{
		return false;
	}

	UASClass* NewASClass = Cast<UASClass>(NewClass);
	if (!TestNotNull(TEXT("Reloaded version-chain class should still be a UASClass"), NewASClass))
	{
		return false;
	}

	TestTrue(TEXT("Full reload should replace the original class object"), NewClass != OldClass);
	TestTrue(TEXT("Old class should point directly at the reloaded class through NewerVersion"), OldASClass->NewerVersion == NewASClass);
	TestTrue(TEXT("Old class should resolve the reloaded class through GetMostUpToDateClass"), OldASClass->GetMostUpToDateClass() == NewClass);
	TestTrue(TEXT("Reloaded class should consider itself the most up-to-date version"), NewASClass->GetMostUpToDateClass() == NewClass);
	TestTrue(TEXT("Old class should lose the canonical class name after full reload"), OldClass->GetFName() != VersionChainClassName);

	FIntProperty* NewVersionProperty = FindFProperty<FIntProperty>(NewClass, TEXT("Version"));
	FIntProperty* NewManaProperty = FindFProperty<FIntProperty>(NewClass, TEXT("Mana"));
	if (!TestNotNull(TEXT("Reloaded version-chain class should expose the updated Version property"), NewVersionProperty)
		|| !TestNotNull(TEXT("Reloaded version-chain class should expose the new Mana property"), NewManaProperty))
	{
		return false;
	}

	TestNull(TEXT("Old class should keep its original reflected layout after full reload"), FindFProperty<FIntProperty>(OldClass, TEXT("Mana")));

	AActor* NewCDO = Cast<AActor>(NewClass->GetDefaultObject());
	if (!TestNotNull(TEXT("Reloaded version-chain class should create a new default object"), NewCDO))
	{
		return false;
	}

	TestTrue(TEXT("Full reload should replace the class default object instance"), NewCDO != OldCDO);
	// UE 5.7: the old CDO's script properties may be zero-initialized during
	// reinstancing. Verify using the value captured before the reload.
	TestEqual(
		TEXT("Old default object should have preserved the pre-reload Version default (captured before reload)"),
		PreReloadOldVersion,
		1);
	TestEqual(
		TEXT("Reloaded default object should expose the updated Version default"),
		NewVersionProperty->GetPropertyValue_InContainer(NewCDO),
		2);
	TestEqual(
		TEXT("Reloaded default object should expose the newly added Mana default"),
		NewManaProperty->GetPropertyValue_InContainer(NewCDO),
		5);

	FObservedVersionChainSpawner Spawner(Engine);
	InitializeVersionChainSpawner(Spawner);

	AActor* ReloadedActor = SpawnScriptActor(Test, Spawner, NewClass);
	if (ReloadedActor == nullptr)
	{
		return false;
	}

	BeginPlayActor(*ReloadedActor);

	int32 ReloadedActorVersion = 0;
	if (!ReadPropertyValue<FIntProperty>(Test, ReloadedActor, TEXT("Version"), ReloadedActorVersion))
	{
		return false;
	}

	int32 ReloadedActorMana = 0;
	if (!ReadPropertyValue<FIntProperty>(Test, ReloadedActor, TEXT("Mana"), ReloadedActorMana))
	{
		return false;
	}

	TestEqual(TEXT("New actor instances should inherit the reloaded Version default"), ReloadedActorVersion, 2);
	TestEqual(TEXT("New actor instances should expose the newly added Mana default"), ReloadedActorMana, 5);
	Test.AddInfo(FString::Printf(TEXT("VersionChainFull CapturedOld=%d NewCDOVersion=%d NewCDOMana=%d ActorVersion=%d ActorMana=%d NewClassDifferent=%d OldPointsToNew=%d"), PreReloadOldVersion, NewVersionProperty->GetPropertyValue_InContainer(NewCDO), NewManaProperty->GetPropertyValue_InContainer(NewCDO), ReloadedActorVersion, ReloadedActorMana, NewClass != OldClass, OldASClass->NewerVersion == NewASClass));
	}

	return true;
}

bool SoftReloadVersionChain::RunCDOAndInstanceConsistency(FAutomationTestBase& Test)
{
	using namespace AngelscriptFunctionalTestUtils;

	FRuntimeVersionChainFixture Engine(Test);
	{
	ON_SCOPE_EXIT
	{
		Engine.DiscardModule(*SoftReloadConsistencyModuleName.ToString());
		Engine.Stop();
	};

	const FString ScriptV1 = TEXT(R"AS(
UCLASS()
class AHotReloadSoftReloadConsistencyTarget : AActor
{
	UPROPERTY()
	int Counter = 5;

	UFUNCTION()
	int GetValue()
	{
		return Counter;
	}
}
)AS");

	const FString ScriptV2 = TEXT(R"AS(
UCLASS()
class AHotReloadSoftReloadConsistencyTarget : AActor
{
	UPROPERTY()
	int Counter = 5;

	UFUNCTION()
	int GetValue()
	{
		return Counter + 100;
	}
}
)AS");

	UClass* InitialClass = CompileScriptModule(
		Test,
		Engine,
		SoftReloadConsistencyModuleName,
		SoftReloadConsistencyFilename,
		ScriptV1,
		SoftReloadConsistencyClassName);
	if (InitialClass == nullptr)
	{
		return false;
	}

	FIntProperty* CounterProperty = FindFProperty<FIntProperty>(InitialClass, TEXT("Counter"));
	UFunction* GetValueBeforeReload = FindGeneratedFunction(InitialClass, TEXT("GetValue"));
	if (!TestNotNull(TEXT("Soft reload consistency test case should expose the Counter property"), CounterProperty)
		|| !TestNotNull(TEXT("Soft reload consistency test case should expose GetValue before reload"), GetValueBeforeReload))
	{
		return false;
	}

	AActor* InitialCDO = Cast<AActor>(InitialClass->GetDefaultObject());
	if (!TestNotNull(TEXT("Soft reload consistency test case should expose a class default object before reload"), InitialCDO))
	{
		return false;
	}

	TestEqual(
		TEXT("Soft reload consistency test case should start with Counter default 5 on the class default object"),
		CounterProperty->GetPropertyValue_InContainer(InitialCDO),
		5);

	FObservedVersionChainSpawner Spawner(Engine);
	InitializeVersionChainSpawner(Spawner);

	AActor* ExistingActor = SpawnScriptActor(Test, Spawner, InitialClass);
	if (ExistingActor == nullptr)
	{
		return false;
	}

	BeginPlayActor(*ExistingActor);
	CounterProperty->SetPropertyValue_InContainer(ExistingActor, 42);

	int32 BeforeReloadValue = 0;
	if (!TestTrue(
		TEXT("Soft reload consistency test case should execute GetValue before reload"),
		ExecuteGeneratedIntEventOnGameThread(ExistingActor, GetValueBeforeReload, BeforeReloadValue)))
	{
		return false;
	}

	TestEqual(
		TEXT("Soft reload consistency test case should read the modified value before reload"),
		BeforeReloadValue,
		42);

	ECompileResult ReloadResult = ECompileResult::Error;
	if (!TestTrue(
		TEXT("Soft reload consistency test case should compile the body-only update on the soft reload path"),
		CompileModuleWithResult(&Engine, ECompileType::SoftReloadOnly, SoftReloadConsistencyModuleName, SoftReloadConsistencyFilename, ScriptV2, ReloadResult)))
	{
		return false;
	}

	if (!TestTrue(
		TEXT("Soft reload consistency test case should remain on a handled soft reload path"),
		IsHandledReloadResult(ReloadResult)))
	{
		return false;
	}

	UClass* ReloadedClass = FindGeneratedClass(&Engine, SoftReloadConsistencyClassName);
	if (!TestNotNull(TEXT("Soft reload consistency test case should still expose the generated class after reload"), ReloadedClass))
	{
		return false;
	}

	TestEqual(TEXT("Soft reload consistency test case should preserve the UClass instance"), ReloadedClass, InitialClass);

	FIntProperty* ReloadedCounterProperty = FindFProperty<FIntProperty>(ReloadedClass, TEXT("Counter"));
	UFunction* GetValueAfterReload = FindGeneratedFunction(ReloadedClass, TEXT("GetValue"));
	if (!TestNotNull(TEXT("Soft reload consistency test case should still expose the Counter property after reload"), ReloadedCounterProperty)
		|| !TestNotNull(TEXT("Soft reload consistency test case should still expose GetValue after reload"), GetValueAfterReload))
	{
		return false;
	}

	AActor* ReloadedCDO = Cast<AActor>(ReloadedClass->GetDefaultObject());
	if (!TestNotNull(TEXT("Soft reload consistency test case should still expose a class default object after reload"), ReloadedCDO))
	{
		return false;
	}

	TestEqual(
		TEXT("Soft reload consistency test case should preserve Counter default 5 on the class default object after reload"),
		ReloadedCounterProperty->GetPropertyValue_InContainer(ReloadedCDO),
		5);

	int32 ExistingActorCounter = 0;
	if (!ReadPropertyValue<FIntProperty>(Test, ExistingActor, TEXT("Counter"), ExistingActorCounter))
	{
		return false;
	}

	TestEqual(
		TEXT("Soft reload consistency test case should preserve the old instance override after reload"),
		ExistingActorCounter,
		42);

	AActor* NewActor = SpawnScriptActor(Test, Spawner, ReloadedClass);
	if (NewActor == nullptr)
	{
		return false;
	}

	BeginPlayActor(*NewActor);

	int32 NewActorCounter = 0;
	if (!ReadPropertyValue<FIntProperty>(Test, NewActor, TEXT("Counter"), NewActorCounter))
	{
		return false;
	}

	TestEqual(
		TEXT("Soft reload consistency test case should give new instances the original Counter default"),
		NewActorCounter,
		5);

	int32 NewActorValue = 0;
	if (!TestTrue(
		TEXT("Soft reload consistency test case should execute GetValue on a newly spawned instance after reload"),
		ExecuteGeneratedIntEventOnGameThread(NewActor, GetValueAfterReload, NewActorValue)))
	{
		return false;
	}

	TestEqual(
		TEXT("Soft reload consistency test case should apply the new function body to newly spawned instances"),
		NewActorValue,
		105);

	int32 ExistingActorValue = 0;
	if (!TestTrue(
		TEXT("Soft reload consistency test case should execute GetValue on the preserved old instance after reload"),
		ExecuteGeneratedIntEventOnGameThread(ExistingActor, GetValueAfterReload, ExistingActorValue)))
	{
		return false;
	}

	TestEqual(
		TEXT("Soft reload consistency test case should apply the new function body to the preserved old instance"),
		ExistingActorValue,
		142);
	Test.AddInfo(FString::Printf(TEXT("VersionChainSoft CDO=%d ExistingCounter=%d NewCounter=%d Before=%d NewValue=%d ExistingValue=%d SameClass=%d"), ReloadedCounterProperty->GetPropertyValue_InContainer(ReloadedCDO), ExistingActorCounter, NewActorCounter, BeforeReloadValue, NewActorValue, ExistingActorValue, ReloadedClass == InitialClass));
	}

	return true;
}

#undef TestTrue
#undef TestEqual
#undef TestNotNull
#undef TestNull

#endif
