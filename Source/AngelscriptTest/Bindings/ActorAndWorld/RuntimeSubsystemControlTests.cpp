#include "CQTest.h"
#include "Subsystem/ScriptEngineSubsystem.h"
#include "Subsystem/ScriptLocalPlayerSubsystem.h"
#include "Subsystems/SubsystemCollection.h"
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
namespace AngelscriptSubsystemControlTests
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


    bool StartSource(FAutomationTestBase& Test,FSubsystemFixture& Fixture,const FString& Source,const TCHAR* Filename)
    {const bool Ready=Fixture.Load(Source,Filename);if(!Ready)Test.AddError(Fixture.Error);return Ready;}
    bool ExecuteGlobalIntWithObjects(FAutomationTestBase& Test,FAngelscriptRuntime& Runtime,const TCHAR* Declaration,TArrayView<UObject* const> Args,UObject* WorldContext,int32& Out)
    {
        auto* Engine=Runtime.GetScriptEngine();if(!Test.TestNotNull(TEXT("Owned Runtime Engine"),Engine))return false;
        asIScriptFunction* Function=nullptr;const FTCHARToUTF8 Decl(Declaration);
        for(asUINT Index=0;Index<Engine->GetModuleCount();++Index)
            if(auto* Module=Engine->GetModuleByIndex(Index))if(auto* Found=Module->GetFunctionByDecl(Decl.Get())){if(Function){Test.AddError(TEXT("Ambiguous global function"));return false;}Function=Found;}
        if(!Test.TestNotNull(TEXT("Original global script function"),Function))return false;
        auto* Owner=FAngelscriptEngine::TryGetByScriptEngine(Engine);if(!Test.TestNotNull(TEXT("Exact Runtime context"),Owner))return false;
        FAngelscriptEngineScope Scope(*Owner,WorldContext);
        asIScriptContext* Context=Engine->CreateContext();if(!Test.TestNotNull(TEXT("Owned execution Context"),Context))return false;
        ON_SCOPE_EXIT{Context->Release();};
        if(!Test.TestEqual(TEXT("Prepare original function"),Context->Prepare(Function),0)||!Test.TestEqual(TEXT("Original object argument count"),Function->GetParamCount(),asUINT(Args.Num())))return false;
        for(int32 Index=0;Index<Args.Num();++Index)if(!Test.TestEqual(TEXT("Set native object argument"),Context->SetArgObject(Index,Args[Index]),0))return false;
        const int32 State=Context->Execute();
        if(State!=asEXECUTION_FINISHED)Test.AddError(FString::Printf(TEXT("Original subsystem function failed: %s"),UTF8_TO_TCHAR(Context->GetExceptionString())));
        if(!Test.TestEqual(TEXT("Original function executed"),State,int32(asEXECUTION_FINISHED)))return false;
        Out=static_cast<int32>(Context->GetReturnDWord());return true;
    }
	struct FStandaloneLocalPlayerFixture
	{
		~FStandaloneLocalPlayerFixture()
		{
			Shutdown();
		}

		bool Initialize(FAutomationTestBase& Test)
		{
			if (!Test.TestNotNull(TEXT("Subsystem local-player fixture should have a live GEngine"), GEngine))
			{
				return false;
			}

			const FName PackageName = MakeUniqueObjectName(
				nullptr,
				UPackage::StaticClass(),
				FName(TEXT("/Angelscript_Test_SubsystemBindingsLocalPlayer")));
			Package = NewObject<UPackage>(GetTransientPackage(), PackageName, RF_Transient);
			if (!Test.TestNotNull(TEXT("Subsystem local-player fixture should create a transient world package"), Package))
			{
				return false;
			}

			GameInstance = NewObject<UGameInstance>(GEngine, UGameInstance::StaticClass());
			if (!Test.TestNotNull(TEXT("Subsystem local-player fixture should create an engine-owned game instance"), GameInstance))
			{
				return false;
			}

			GameInstance->InitializeStandalone(TEXT("AngelscriptSubsystemBindingsLocalPlayerWorld"), Package);
			World = GameInstance->GetWorld();
			WorldContext = GameInstance->GetWorldContext();
			bool bHasWorldContext = true;
			bHasWorldContext &= Test.TestNotNull(TEXT("Subsystem local-player fixture should initialize a standalone world"), World);
			bHasWorldContext &= Test.TestNotNull(TEXT("Subsystem local-player fixture should expose a world context"), WorldContext);
			if (!bHasWorldContext)
			{
				return false;
			}

			UClass* ViewportClass = GEngine->GameViewportClientClass != nullptr
				? GEngine->GameViewportClientClass.Get()
				: UGameViewportClient::StaticClass();
			GameViewport = NewObject<UGameViewportClient>(GEngine, ViewportClass);
			if (!Test.TestNotNull(TEXT("Subsystem local-player fixture should create a viewport client"), GameViewport))
			{
				return false;
			}

			GameViewport->Init(*WorldContext, GameInstance, /*bCreateNewAudioDevice*/false);
			WorldContext->GameViewport = GameViewport;
			return true;
		}

		void Shutdown()
		{
			if (GameInstance == nullptr && World == nullptr)
			{
				return;
			}

			if (World != nullptr)
			{
				World->BeginTearingDown();
			}

			if (GameInstance != nullptr)
			{
				GameInstance->Shutdown();
			}

			if (WorldContext != nullptr)
			{
				WorldContext->GameViewport = nullptr;
			}

			if (World != nullptr)
			{
				World->DestroyWorld(false);
				if (GEngine != nullptr)
				{
					GEngine->DestroyWorldContext(World);
				}
			}

			GameViewport = nullptr;
			WorldContext = nullptr;
			World = nullptr;
			GameInstance = nullptr;
			Package = nullptr;
		}

		UPackage* Package = nullptr;
		UGameInstance* GameInstance = nullptr;
		UWorld* World = nullptr;
		FWorldContext* WorldContext = nullptr;
		UGameViewportClient* GameViewport = nullptr;
	};

    int32 Int(UObject* Object,const TCHAR* Name)
    {const auto* P=Object?FindFProperty<FIntProperty>(Object->GetClass(),Name):nullptr;return P?P->GetPropertyValue_InContainer(Object):MIN_int32;}
    double Number(UObject* Object,const TCHAR* Name)
    {const auto* P=Object?FindFProperty<FDoubleProperty>(Object->GetClass(),Name):nullptr;return P?P->GetPropertyValue_InContainer(Object):-1.0;}
    const TCHAR* EngineSource=TEXT(R"AS(
UCLASS()
class UEngineOwnerControl : UScriptEngineSubsystem
{
    UPROPERTY() int InitializeCount = 0;
    UPROPERTY() int DeinitializeCount = 0;
    UPROPERTY() int TickCount = 0;
    UPROPERTY() float TotalDelta = 0.0f;
    UFUNCTION(BlueprintOverride) void Initialize(){InitializeCount++;}
    UFUNCTION(BlueprintOverride) void Deinitialize(){DeinitializeCount++;}
    UFUNCTION(BlueprintOverride) void Tick(float DeltaTime){TickCount++;TotalDelta+=DeltaTime;}
}
)AS");
    const TCHAR* LocalSource=TEXT(R"AS(
UCLASS()
class ULocalOwnerControl : UScriptLocalPlayerSubsystem
{
    UPROPERTY() int InitializeCount = 0;
    UPROPERTY() int DeinitializeCount = 0;
    UFUNCTION(BlueprintOverride) void Initialize(){InitializeCount++;}
    UFUNCTION(BlueprintOverride) void Deinitialize(){DeinitializeCount++;}
}
)AS");
    UClass* LoadClass(FAutomationTestBase& Test,FSubsystemFixture& Fixture,const TCHAR* Source,const TCHAR* Name)
    {if(!StartSource(Test,Fixture,Source,TEXT("SubsystemControl.as")))return nullptr;UClass* Class=Fixture.Runtime.FindScriptClass(Name);Test.TestNotNull(TEXT("Published subsystem control"),Class);return Class;}
TEST_CLASS_WITH_FLAGS(SubsystemControls,"Angelscript.UnitTest.Runtime",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
{
    TEST_METHOD(EngineNativeCollectionTicksDeinitializesAndRetires)
    {
        FSubsystemFixture Source;
        UClass* Class=LoadClass(*TestRunner,Source,EngineSource,TEXT("UEngineOwnerControl"));if(!Class)return;
        ON_SCOPE_EXIT{FSubsystemCollectionBase::DeactivateExternalSubsystem(Class);};
        TestRunner->TestNull(TEXT("No ambient Engine after publication"),FAngelscriptEngine::TryGetCurrentEngine());
        TStrongObjectPtr<UScriptEngineSubsystem> First(Cast<UScriptEngineSubsystem>(GEngine->GetEngineSubsystemBase(Class)));
        ASSERT_THAT(IsNotNull(First.Get()));
        TestRunner->TestEqual(TEXT("Native Engine collection initialized once"),Int(First.Get(),TEXT("InitializeCount")),1);
        TestRunner->TestTrue(TEXT("Exact Engine owner resolves without ambient scope"),First->CanCallScriptFunctions());
        TestRunner->TestTrue(TEXT("Initialized Engine subsystem may tick"),First->IsAllowedToTick());
        First->Tick(0.125f);First->Tick(0.125f);
        TestRunner->TestEqual(TEXT("Native Engine ticks reach script"),Int(First.Get(),TEXT("TickCount")),2);
        TestRunner->TestEqual(TEXT("Engine delta preserved"),Number(First.Get(),TEXT("TotalDelta")),0.25);
        FSubsystemCollectionBase::DeactivateExternalSubsystem(Class);
        TestRunner->TestNull(TEXT("Native collection releases deactivated instance"),GEngine->GetEngineSubsystemBase(Class));
        TestRunner->TestEqual(TEXT("Deactivation calls script Deinitialize once"),Int(First.Get(),TEXT("DeinitializeCount")),1);
        TestRunner->TestFalse(TEXT("Deinitialized Engine flag cleared"),First->IsInitialized());
        TestRunner->TestFalse(TEXT("Deinitialized Engine cannot tick"),First->IsAllowedToTick());
        FSubsystemCollectionBase::ActivateExternalSubsystem(Class);
        TStrongObjectPtr<UScriptEngineSubsystem> Second(Cast<UScriptEngineSubsystem>(GEngine->GetEngineSubsystemBase(Class)));
        ASSERT_THAT(IsNotNull(Second.Get()));TestRunner->TestNotEqual(TEXT("Reactivation creates a new native instance"),First.Get(),Second.Get());
        FSubsystemCollectionBase::ActivateExternalSubsystem(Class);
        TestRunner->TestEqual(TEXT("Repeated activation retains instance"),GEngine->GetEngineSubsystemBase(Class),static_cast<UEngineSubsystem*>(Second.Get()));
        TestRunner->TestEqual(TEXT("Repeated activation cannot initialize twice"),Int(Second.Get(),TEXT("InitializeCount")),1);
        Source.Runtime.Stop();
        TestRunner->TestNull(TEXT("Runtime stop removes its actual Engine subsystem"),GEngine->GetEngineSubsystemBase(Class));
        TestRunner->TestEqual(TEXT("Runtime stop deinitializes before retiring script"),Int(Second.Get(),TEXT("DeinitializeCount")),1);
        TestRunner->TestFalse(TEXT("Retired Engine cannot call script"),Second->CanCallScriptFunctions());
        TestRunner->TestFalse(TEXT("Retired Engine cannot tick"),Second->IsAllowedToTick());
    }
    TEST_METHOD(LocalPlayerCollectionsKeepInstancesSeparateAndDetachOnStop)
    {
        FSubsystemFixture Source;
        UClass* Class=LoadClass(*TestRunner,Source,LocalSource,TEXT("ULocalOwnerControl"));if(!Class)return;
        FStandaloneLocalPlayerFixture Native;ASSERT_THAT(IsTrue(Native.Initialize(*TestRunner)));
        FString Error;ULocalPlayer* A=Native.GameInstance->CreateLocalPlayer(0,Error,false);ASSERT_THAT(IsNotNull(A));ASSERT_THAT(IsTrue(Error.IsEmpty()));
        ULocalPlayer* B=Native.GameInstance->CreateLocalPlayer(1,Error,false);ASSERT_THAT(IsNotNull(B));ASSERT_THAT(IsTrue(Error.IsEmpty()));
        TStrongObjectPtr<UScriptLocalPlayerSubsystem> One(Cast<UScriptLocalPlayerSubsystem>(A->GetSubsystemBase(Class))),Two(Cast<UScriptLocalPlayerSubsystem>(B->GetSubsystemBase(Class)));
        TestRunner->TestNotNull(TEXT("First LocalPlayer collection creates script instance"),One.Get());
        TestRunner->TestNotNull(TEXT("Second LocalPlayer collection creates script instance"),Two.Get());if(!One||!Two)return;
        TestRunner->TestNotEqual(TEXT("Each LocalPlayer owns its instance"),One.Get(),Two.Get());
        TestRunner->TestEqual(TEXT("First native owner"),One->GetLocalPlayer<ULocalPlayer>(),A);
        TestRunner->TestEqual(TEXT("Second native owner"),Two->GetLocalPlayer<ULocalPlayer>(),B);
        TestRunner->TestEqual(TEXT("First initialized once"),Int(One.Get(),TEXT("InitializeCount")),1);
        TestRunner->TestEqual(TEXT("Second initialized once"),Int(Two.Get(),TEXT("InitializeCount")),1);
        TestRunner->TestTrue(TEXT("First owner callable without ambient Engine"),One->CanCallScriptFunctions());
        TestRunner->TestTrue(TEXT("Second owner callable without ambient Engine"),Two->CanCallScriptFunctions());
        Native.GameInstance->RemoveLocalPlayer(A);
        TestRunner->TestEqual(TEXT("Removed LocalPlayer deinitializes once"),Int(One.Get(),TEXT("DeinitializeCount")),1);
        TestRunner->TestEqual(TEXT("Removing first does not stop second"),Int(Two.Get(),TEXT("DeinitializeCount")),0);
        Source.Runtime.Stop();
        TestRunner->TestNull(TEXT("Runtime stop removes script LocalPlayer subsystem"),B->GetSubsystemBase(Class));
        TestRunner->TestEqual(TEXT("Runtime stop deinitializes remaining LocalPlayer instance"),Int(Two.Get(),TEXT("DeinitializeCount")),1);
        TestRunner->TestFalse(TEXT("Retired LocalPlayer cannot call script"),Two->CanCallScriptFunctions());
    }
    TEST_METHOD(EngineOwnersIgnoreForeignAmbientContextAndSurviveAnotherStop)
    {
        FSubsystemFixture First,Second;
        UClass* A=LoadClass(*TestRunner,First,EngineSource,TEXT("UEngineOwnerControl"));if(!A)return;
        UClass* B=LoadClass(*TestRunner,Second,EngineSource,TEXT("UEngineOwnerControl"));if(!B)return;
        ON_SCOPE_EXIT{FSubsystemCollectionBase::DeactivateExternalSubsystem(A);FSubsystemCollectionBase::DeactivateExternalSubsystem(B);};
        TStrongObjectPtr<UScriptEngineSubsystem> One(Cast<UScriptEngineSubsystem>(GEngine->GetEngineSubsystemBase(A))),Two(Cast<UScriptEngineSubsystem>(GEngine->GetEngineSubsystemBase(B)));
        ASSERT_THAT(IsNotNull(One.Get()));ASSERT_THAT(IsNotNull(Two.Get()));
        auto* Foreign=FAngelscriptEngine::TryGetByScriptEngine(Second.Runtime.GetScriptEngine());ASSERT_THAT(IsNotNull(Foreign));
        {FAngelscriptEngineScope Scope(*Foreign);TestRunner->TestTrue(TEXT("Different ambient Engine cannot block exact owner"),One->CanCallScriptFunctions());One->Tick(0.25f);}
        TestRunner->TestEqual(TEXT("Only first receives foreign-scope call"),Int(One.Get(),TEXT("TickCount")),1);
        TestRunner->TestEqual(TEXT("Second remains unchanged"),Int(Two.Get(),TEXT("TickCount")),0);
        Second.Runtime.Stop();
        TestRunner->TestNull(TEXT("Second collection entry retired"),GEngine->GetEngineSubsystemBase(B));
        TestRunner->TestEqual(TEXT("First collection entry preserved"),GEngine->GetEngineSubsystemBase(A),static_cast<UEngineSubsystem*>(One.Get()));
        One->Tick(0.25f);TestRunner->TestEqual(TEXT("First still callable"),Int(One.Get(),TEXT("TickCount")),2);
        TestRunner->TestNull(TEXT("Ambient Engine restored"),FAngelscriptEngine::TryGetCurrentEngine());
    }
    TEST_METHOD(EngineAndLocalPlayerCreationPoliciesRejectInstances)
    {
        FSubsystemFixture Source;
        const TCHAR* Code=TEXT(R"AS(
UCLASS()
class UDeclinedEngineControl : UScriptEngineSubsystem
{
    UFUNCTION(BlueprintOverride) bool ShouldCreateSubsystem(UObject Outer) const{return false;}
}
UCLASS()
class UDeclinedLocalControl : UScriptLocalPlayerSubsystem
{
    UFUNCTION(BlueprintOverride) bool ShouldCreateSubsystem(UObject Outer) const{return false;}
}
)AS");
        UClass* EngineClass=LoadClass(*TestRunner,Source,Code,TEXT("UDeclinedEngineControl"));if(!EngineClass)return;
        UClass* LocalClass=Source.Runtime.FindScriptClass(TEXT("UDeclinedLocalControl"));ASSERT_THAT(IsNotNull(LocalClass));
        TestRunner->TestTrue(TEXT("Engine class has live owner before policy"),EngineClass->GetDefaultObject<UScriptEngineSubsystem>()->CanCallScriptFunctions());
        TestRunner->TestFalse(TEXT("Engine script policy rejects native owner"),EngineClass->GetDefaultObject<UScriptEngineSubsystem>()->ShouldCreateSubsystem(GEngine));
        FSubsystemCollectionBase::ActivateExternalSubsystem(EngineClass);ON_SCOPE_EXIT{FSubsystemCollectionBase::DeactivateExternalSubsystem(EngineClass);};
        TestRunner->TestNull(TEXT("Rejected Engine policy creates no collection entry"),GEngine->GetEngineSubsystemBase(EngineClass));
        FStandaloneLocalPlayerFixture Native;ASSERT_THAT(IsTrue(Native.Initialize(*TestRunner)));
        FString Error;ULocalPlayer* Player=Native.GameInstance->CreateLocalPlayer(0,Error,false);ASSERT_THAT(IsNotNull(Player));
        TestRunner->TestTrue(TEXT("LocalPlayer class has live owner before policy"),LocalClass->GetDefaultObject<UScriptLocalPlayerSubsystem>()->CanCallScriptFunctions());
        TestRunner->TestFalse(TEXT("LocalPlayer script policy rejects native owner"),LocalClass->GetDefaultObject<UScriptLocalPlayerSubsystem>()->ShouldCreateSubsystem(Player));
        TestRunner->TestNull(TEXT("Rejected LocalPlayer policy creates no collection entry"),Player->GetSubsystemBase(LocalClass));
    }
};
}
#endif
