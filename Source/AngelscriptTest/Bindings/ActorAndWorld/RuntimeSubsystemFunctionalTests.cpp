#include "CQTest.h"
#include "Core/AngelscriptEngine.h"
#include "Core/AngelscriptSubsystem.h"
#include "AngelscriptInclude.h"
#include "Framework/RuntimeSubsystemTestTypes.h"
#include "Engine/GameViewportClient.h"
#include "Engine/LocalPlayer.h"
#include "EnhancedInputSubsystems.h"
#include "Net/Subsystems/NetworkSubsystem.h"
#include "Misc/ScopeExit.h"
#include "UObject/Package.h"
#include "Blueprint/UserWidget.h"
#include "Runtime/AngelscriptRuntime.h"
#include "Components/ActorComponent.h"
#include "Components/ArrowComponent.h"
#include "Components/AudioComponent.h"
#include "Components/InputComponent.h"
#include "Components/SceneComponent.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "GameFramework/Controller.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "UObject/StructOnScope.h"
#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Guid.h"
#include "Misc/Paths.h"
#include "UObject/Class.h"
#include "UObject/StrongObjectPtr.h"
#include "UObject/UnrealType.h"

#if WITH_ANGELSCRIPT_TESTS && WITH_DEV_AUTOMATION_TESTS
namespace AngelscriptSubsystemFunctionalTests
{
    struct FSubsystemFixture
    {
        const FString Id=FGuid::NewGuid().ToString(EGuidFormats::Digits);
        const FString Root=FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("AgentTemp/ue-integration/restored-subsystems")/Id);
        FAngelscriptRuntime Runtime;
        TStrongObjectPtr<UGameInstance> Instance;
        UWorld* World=nullptr;
        FString Error;
        bool Load(const FString& Source,const TCHAR* Filename)
        {
            if(!IFileManager::Get().MakeDirectory(*Root,true)||!FFileHelper::SaveStringToFile(Source,*(Root/Filename)))
            {Error=TEXT("Could not write old component source");return false;}
            FAngelscriptRuntimeStartupRequest Request{true,true};Request.SourceRoots.Add(Root);
            Request.ScriptPackageName=TEXT("/Script/ASSubsystem_")+Id;
            Runtime.Start(Request);Error=Runtime.GetDiagnostic();return Runtime.IsReady();
        }
        bool CreateWorld()
        {
            if(World)return true;
            if(!GEngine){Error=TEXT("Missing engine");return false;}
            Instance.Reset(NewObject<UGameInstance>(GEngine));
            Instance->InitializeStandalone(FName(*(TEXT("ASSubsystem_")+Id)),GetTransientPackage());
            World=Instance->GetWorld();if(!World){Error=TEXT("Missing initialized World");return false;}
            FURL URL;URL.AddOption(TEXT("game=/Script/Engine.GameModeBase"));
            if(!World->SetGameMode(URL)){Error=TEXT("Could not set component World GameMode");return false;}
            World->InitializeActorsForPlay(URL);return World->AreActorsInitialized();
        }
        AActor* Spawn(UClass* Class)
        {return Class&&CreateWorld()?World->SpawnActor<AActor>(Class,FTransform::Identity):nullptr;}
        void BeginPlay(){if(World&&!World->HasBegunPlay())World->BeginPlay();}
        void TickWorld(float DeltaTime,int32 Count)
        {for(int32 Index=0;Index<Count;++Index){++GFrameCounter;World->Tick(LEVELTICK_All,DeltaTime);}}
        ~FSubsystemFixture()
        {
            if(!World)return;
            if(World->HasBegunPlay())World->EndPlay(EEndPlayReason::Quit);
            if(!World->bIsTearingDown)World->BeginTearingDown();
            if(Instance)Instance->Shutdown();
            GEngine->ShutdownWorldNetDriver(World);World->DestroyWorld(false);GEngine->DestroyWorldContext(World);
        }
    };


TEST_CLASS_WITH_FLAGS(SubsystemFunctional,"Angelscript.UnitTest.Runtime",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
{
    TEST_METHOD(WorldLifecycle)
    {
        FSubsystemFixture Fixture;
        const bool bCompiled=Fixture.Load(TEXT(R"AS(
UCLASS()
class UTestWorldLifecycleTracker : UScriptWorldSubsystem
{
	UFUNCTION(BlueprintOverride)
	void Initialize()
	{
	}

	UFUNCTION(BlueprintOverride)
	void Deinitialize()
	{
	}
}
)AS"),TEXT("TestWorldSubsystemLifecycle.as"));
        if(!bCompiled)TestRunner->AddError(Fixture.Error);
	ASSERT_THAT(IsTrue(bCompiled, TEXT("Script world subsystem lifecycle subclass should compile after TObjectPtr fix")));
    }
    TEST_METHOD(WorldTick)
    {
        FSubsystemFixture Fixture;
        const bool bCompiled=Fixture.Load(TEXT(R"AS(
UCLASS()
class UTestWorldTicker : UScriptWorldSubsystem
{
	UFUNCTION(BlueprintOverride)
	void Tick(float DeltaTime)
	{
	}
}
)AS"),TEXT("TestWorldSubsystemTick.as"));
        if(!bCompiled)TestRunner->AddError(Fixture.Error);
	ASSERT_THAT(IsTrue(bCompiled, TEXT("Script world subsystem tick subclass should compile after TObjectPtr fix")));
    }
    TEST_METHOD(WorldActorAccess)
    {
        FSubsystemFixture Fixture;
        const bool bCompiled=Fixture.Load(TEXT(R"AS(
UCLASS()
class UTestWorldActorWatcher : UScriptWorldSubsystem
{
	UFUNCTION(BlueprintOverride)
	void Tick(float DeltaTime)
	{
		GetWorld().GetPersistentLevel().GetActors().Num();
	}
}

UCLASS()
class ATestWorldSubsystemActorAccessActor : AActor
{
}
)AS"),TEXT("TestWorldSubsystemActorAccess.as"));
        if(!bCompiled)TestRunner->AddError(Fixture.Error);
	ASSERT_THAT(IsTrue(bCompiled, TEXT("Script world subsystem actor access subclass should compile after TObjectPtr fix")));
    }
    TEST_METHOD(GameInstanceLifecycle)
    {
        FSubsystemFixture Fixture;
        const bool bCompiled=Fixture.Load(TEXT(R"AS(
UCLASS()
class UTestGameInstanceLifecycleTracker : UScriptGameInstanceSubsystem
{
	UFUNCTION(BlueprintOverride)
	void Initialize()
	{
	}

	UFUNCTION(BlueprintOverride)
	void Deinitialize()
	{
	}
}
)AS"),TEXT("TestGameInstanceSubsystemLifecycle.as"));
        if(!bCompiled)TestRunner->AddError(Fixture.Error);
	ASSERT_THAT(IsTrue(bCompiled, TEXT("Script game-instance subsystem lifecycle subclass should compile after TObjectPtr fix")));
    }
};
}
#endif
