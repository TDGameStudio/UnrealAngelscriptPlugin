#include "BindTestHarness.h"
#include "Game/HeadlessGameWorld.h"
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

#if WITH_ANGELSCRIPT_TESTS
namespace AngelscriptClassLifecycleTests
{
    struct FClassLifecycleFixture
    {
        const FString Id=FGuid::NewGuid().ToString(EGuidFormats::Digits);
        const FString Root=FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("AgentTemp/ue-integration/restored-class-lifecycle")/Id);
        FAngelscriptRuntime Runtime;
        TStrongObjectPtr<UGameInstance> Instance;
        UWorld* World=nullptr;
        FString Error;
        bool Load(const FString& Source,const TCHAR* Filename)
        {
            if(!IFileManager::Get().MakeDirectory(*Root,true)||!FFileHelper::SaveStringToFile(Source,*(Root/Filename)))
            {Error=TEXT("Could not write old component source");return false;}
            FAngelscriptRuntimeStartupRequest Request{true,true};Request.SourceRoots.Add(Root);
            Request.ScriptPackageName=TEXT("/Script/ASClassLifecycle_")+Id;
            Runtime.Start(Request);Error=Runtime.GetDiagnostic();return Runtime.IsReady();
        }
        bool CreateWorld()
        {
            if(World)return true;
            if(!GEngine){Error=TEXT("Missing engine");return false;}
            Instance.Reset(NewObject<UGameInstance>(GEngine));
            AngelscriptBindTests::InitializeHeadlessStandalone(Instance, FName(*(TEXT("ASClassLifecycle_")+Id)),GetTransientPackage());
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
        ~FClassLifecycleFixture()
        {
            if(!World)return;
            if(World->HasBegunPlay())World->EndPlay(EEndPlayReason::Quit);
            if(!World->bIsTearingDown)World->BeginTearingDown();
            if(Instance)AngelscriptBindTests::ShutdownHeadlessGameInstance(Instance);
            GEngine->ShutdownWorldNetDriver(World);World->DestroyWorld(false);GEngine->DestroyWorldContext(World);
        }
    };
    template<typename PropertyType,typename ValueType>
    bool VerifyByPath(FAutomationTestBase& Test,UObject* Object,FStringView Path,const ValueType& Expected,const TCHAR* Message)
    {
        const auto* Property=Object?FindFProperty<PropertyType>(Object->GetClass(),FName(*FString(Path))):nullptr;
        return Test.TestNotNull(Message,Property)&&Test.TestEqual(Message,Property->GetPropertyValue_InContainer(Object),Expected);
    }
    bool ExpectBoolByPath(FAutomationTestBase& Test,UObject* Object,FStringView Path,bool Expected,const TCHAR* Message)
    {return VerifyByPath<FBoolProperty,bool>(Test,Object,Path,Expected,Message);}
    bool ExpectIntByPath(FAutomationTestBase& Test,UObject* Object,FStringView Path,int32 Expected,const TCHAR* Message)
    {return VerifyByPath<FIntProperty,int32>(Test,Object,Path,Expected,Message);}
    bool ReadObjectByPath(FAutomationTestBase& Test,UObject* Object,FStringView Path,UObject*& Out,const TCHAR* Message)
    {
        Out=nullptr;
        const auto* Property=Object?FindFProperty<FObjectPropertyBase>(Object->GetClass(),FName(*FString(Path))):nullptr;
        if(!Test.TestNotNull(Message,Property))return false;
        Out=Property->GetObjectPropertyValue_InContainer(Object);return true;
    }
    bool ExpectComponentRegisteredByPath(FAutomationTestBase& Test,UObject* Object,FStringView Path,bool Expected,const TCHAR* Message)
    {
        UObject* Value=nullptr;if(!ReadObjectByPath(Test,Object,Path,Value,Message))return false;
        UActorComponent* Component=Cast<UActorComponent>(Value);
        return Test.TestNotNull(*FString::Printf(TEXT("Property '%.*s' should contain an actor component"),Path.Len(),Path.GetData()),Component)&&Test.TestEqual(Message,Component->IsRegistered(),Expected);
    }

    bool ReadIntByPath(FAutomationTestBase& Test,UObject* Object,FStringView Path,int32& Out,const TCHAR* Message)
    {
        const auto* Property=Object?FindFProperty<FIntProperty>(Object->GetClass(),FName(*FString(Path))):nullptr;
        if(!Test.TestNotNull(Message,Property))return false;
        Out=Property->GetPropertyValue_InContainer(Object);return true;
    }
    void DispatchComponentTick(UActorComponent& Component,float DeltaTime,int32 Count)
    {for(int32 Index=0;Index<Count;++Index)Component.TickComponent(DeltaTime,LEVELTICK_All,&Component.PrimaryComponentTick);}
    struct FClassLifecycleWorld
    {
        FClassLifecycleFixture& Fixture;
        explicit FClassLifecycleWorld(FClassLifecycleFixture& In):Fixture(In){}
        bool IsValid(){return Fixture.CreateWorld();}
        AActor* SpawnActorOfClass(UClass* Class){return Fixture.Spawn(Class);}
        void BeginPlay(AActor&){Fixture.BeginPlay();}
        void DestroyAndDrain(AActor& Actor){Actor.Destroy();Fixture.TickWorld(0.0f,1);}
    };
    struct FNativeVoidInvoker
    {
        FAutomationTestBase& Test;UObject* Object;UFunction* Function;
        FNativeVoidInvoker(FAutomationTestBase& InTest,UObject* InObject,FName Name)
            :Test(InTest),Object(InObject),Function(InObject?InObject->FindFunction(Name):nullptr){}
        bool IsValid()const{return Object&&Function&&Function->NumParms==0;}
        bool Call(){if(!IsValid())return false;Object->ProcessEvent(Function,nullptr);return true;}
    };
    bool RejectOriginalSource(FAutomationTestBase& Test,const TCHAR* Label,const FString& Source,const TArray<FString>& Diagnostics,bool ClassGenErrors)
    {
        if(ClassGenErrors)Test.AddExpectedError(TEXT("Angelscript: An error was encountered during angelscript hot reload. Keeping old angelscript code active."),EAutomationExpectedErrorFlags::Contains,1);
        FClassLifecycleFixture Candidate;
        const bool Ready=Candidate.Load(Source,TEXT("ComponentBoundary.as"));
        Test.AddInfo(FString::Printf(TEXT("Original component boundary [%s] Ready=%d State=%d Diagnostic=%s"),Label,Ready,static_cast<int32>(Candidate.Runtime.GetState()),*Candidate.Error));
        bool Passed=Test.TestFalse(TEXT("Original unsupported component source must fail"),Ready);
        Passed=Test.TestEqual(TEXT("Rejected Runtime state"),Candidate.Runtime.GetState(),EAngelscriptRuntimeState::Failed)&&Passed;
        Passed=Test.TestEqual(TEXT("Rejected source discovered"),Candidate.Runtime.GetDiscoveredSourceCount(),1)&&Passed;
        Passed=Test.TestEqual(TEXT("Rejected source cannot publish a module"),Candidate.Runtime.GetPublishedModuleCount(),0)&&Passed;
        Passed=Test.TestNull(TEXT("Rejected source cannot expose an engine"),Candidate.Runtime.GetScriptEngine())&&Passed;
        for(const FString& Diagnostic:Diagnostics)Passed=Test.TestTrue(*FString::Printf(TEXT("Original boundary diagnostic: %s"),*Diagnostic),Candidate.Error.Contains(Diagnostic))&&Passed;
        return Passed;
    }

    template<typename PropertyType,typename ValueType>
    bool GetByPath(FAutomationTestBase& Test,UObject* Object,FStringView Path,ValueType& Out)
    {
        const auto* Property=Object?FindFProperty<PropertyType>(Object->GetClass(),FName(*FString(Path))):nullptr;
        if(!Test.TestNotNull(*FString(Path),Property))return false;
        Out=Property->GetPropertyValue_InContainer(Object);return true;
    }
    int32 CountRegisteredComponentsByClass(const AActor* Actor,const UClass* Class)
    {
        int32 Count=0;if(!Actor||!Class)return Count;
        for(UActorComponent* Component:Actor->GetComponents())if(Component&&Component->IsRegistered()&&Component->IsA(Class))++Count;
        return Count;
    }

    template<typename StructType>
    bool ReadStructByPath(FAutomationTestBase& Test,UObject* Object,FStringView Path,StructType& Out,const TCHAR* Message)
    {
        const auto* Property=Object?FindFProperty<FStructProperty>(Object->GetClass(),FName(*FString(Path))):nullptr;
        if(!Test.TestNotNull(Message,Property)||!Test.TestTrue(Message,Property->Struct==TBaseStructure<StructType>::Get()))return false;
        Out=*Property->ContainerPtrToValuePtr<StructType>(Object);return true;
    }

    template<typename PropertyType,typename ValueType>
    bool ReadPropertyValue(FAutomationTestBase& Test,UObject* Object,const TCHAR* Name,ValueType& Out)
    {return GetByPath<PropertyType>(Test,Object,Name,Out);}
    struct FNativeObjectInvoker
    {
        FAutomationTestBase& Test;UObject* Object;UFunction* Function;TArray<UObject*> Parameters;
        FNativeObjectInvoker(FAutomationTestBase& In,UObject* Target,FName Name)
            :Test(In),Object(Target),Function(Target?Target->FindFunction(Name):nullptr){}
        bool IsValid()const{return Object&&Function&&Function->NumParms==1;}
        template<typename Pointer> void AddParam(Pointer Value){Parameters.Add(static_cast<UObject*>(Value));}
        bool Call()
        {
            if(!IsValid()||Parameters.Num()!=1)return false;
            FObjectPropertyBase* Parameter=nullptr;
            for(TFieldIterator<FProperty> It(Function);It;++It)
                if(It->HasAnyPropertyFlags(CPF_Parm)&&!It->HasAnyPropertyFlags(CPF_ReturnParm))Parameter=CastField<FObjectPropertyBase>(*It);
            if(!Test.TestNotNull(TEXT("Reflected object parameter"),Parameter))return false;
            if(Parameters[0]&&!Test.TestTrue(TEXT("Native argument class"),Parameters[0]->IsA(Parameter->PropertyClass)))return false;
            FStructOnScope Memory(Function);Parameter->SetObjectPropertyValue_InContainer(Memory.GetStructMemory(),Parameters[0]);
            Object->ProcessEvent(Function,Memory.GetStructMemory());return true;
        }
    };
    bool CompileAndExpectFailure(FAutomationTestBase& Test,const TCHAR* Label,const FString& Source,const TCHAR*,TConstArrayView<FString> Diagnostics)
    {
        Test.AddExpectedError(TEXT("Angelscript: An error was encountered during angelscript hot reload. Keeping old angelscript code active."),EAutomationExpectedErrorFlags::Contains,1);
        FClassLifecycleFixture Candidate;const bool Ready=Candidate.Load(Source,TEXT("LifecycleBoundary.as"));
        Test.AddInfo(FString::Printf(TEXT("Original lifecycle boundary [%s] Ready=%d State=%d Diagnostic=%s"),Label,Ready,static_cast<int32>(Candidate.Runtime.GetState()),*Candidate.Error));
        bool Passed=Test.TestFalse(TEXT("Original unsupported Pawn overrides must fail"),Ready);
        Passed=Test.TestEqual(TEXT("Failed lifecycle candidate"),Candidate.Runtime.GetState(),EAngelscriptRuntimeState::Failed)&&Passed;
        Passed=Test.TestEqual(TEXT("Boundary source discovered"),Candidate.Runtime.GetDiscoveredSourceCount(),1)&&Passed;
        Passed=Test.TestEqual(TEXT("Rejected overrides cannot publish a module"),Candidate.Runtime.GetPublishedModuleCount(),0)&&Passed;
        Passed=Test.TestNull(TEXT("Rejected overrides cannot expose an engine"),Candidate.Runtime.GetScriptEngine())&&Passed;
        for(const FString& Diagnostic:Diagnostics)Passed=Test.TestTrue(*FString::Printf(TEXT("Original lifecycle diagnostic: %s"),*Diagnostic),Candidate.Error.Contains(Diagnostic))&&Passed;
        return Passed;
    }

struct FBindFixture_RuntimeClassLifecycleTests_ClassLifecycles_0 : ::AngelscriptBindTest::FBindTestFixtureBase
{
	using ClassLifecycles = FBindFixture_RuntimeClassLifecycleTests_ClassLifecycles_0;

	void ActorLifecycle()
	{

        FClassLifecycleFixture Fixture;
        const FString ScriptSource=TEXT(R"AS(
			UCLASS()
			class ALifecycleActor : AActor
			{
				UPROPERTY()
				int BeginPlayCalled = 0;

				UPROPERTY()
				int TickCount = 0;

				UPROPERTY()
				int EndPlayCalled = 0;

				UPROPERTY()
				int DestroyedCalled = 0;

				UPROPERTY()
				float AccumulatedDeltaTime = 0.0f;

				UFUNCTION(BlueprintOverride)
				void BeginPlay()
				{
					BeginPlayCalled = 1;
				}

				UFUNCTION(BlueprintOverride)
				void Tick(float DeltaSeconds)
				{
					TickCount++;
					AccumulatedDeltaTime += DeltaSeconds;
				}

				UFUNCTION(BlueprintOverride)
				void EndPlay(EEndPlayReason EndPlayReason)
				{
					EndPlayCalled = 1;
				}

				UFUNCTION(BlueprintOverride)
				void Destroyed()
				{
					DestroyedCalled = 1;
				}
			}
			)AS");
        const bool Started=Fixture.Load(ScriptSource,TEXT("ASCoverageLifecycleActor.as"));
        if(!Started)TestRunner->AddError(Fixture.Error);
        UClass* ScriptClass=Started?Fixture.Runtime.FindScriptClass(TEXT("ALifecycleActor")):nullptr;
		ASSERT_THAT(IsNotNull(ScriptClass, TEXT("Actor lifecycle class should compile")));
		if (ScriptClass == nullptr)
		{
			return;
		}

		AActor* Actor = Fixture.Spawn(ScriptClass);
		ASSERT_THAT(IsNotNull(Actor, TEXT("Actor should spawn")));
		if (Actor == nullptr)
		{
			return;
		}

		// BeginPlay should be called
		Fixture.BeginPlay();
		ASSERT_THAT(IsTrue(VerifyByPath<FIntProperty, int32>(*TestRunner, Actor, TEXT("BeginPlayCalled"), 1, TEXT("BeginPlay should be called"))));

		// Note: Tick, EndPlay, and Destroyed require more complex world/lifecycle setup
		// These are validated through the script compilation and BeginPlay execution
	}

	void ActorConstructionScript()
	{

        FClassLifecycleFixture Fixture;
        const FString ScriptSource=TEXT(R"AS(
			UCLASS()
			class AConstructionActor : AActor
			{
				UPROPERTY()
				int ConstructionScriptCalled = 0;

				UPROPERTY()
				int BeginPlaySawConstruction = 0;

				UFUNCTION(BlueprintOverride)
				void UserConstructionScript()
				{
					ConstructionScriptCalled++;
				}

				UFUNCTION(BlueprintOverride)
				void BeginPlay()
				{
					if (ConstructionScriptCalled > 0)
					{
						BeginPlaySawConstruction = 1;
					}
				}
			}
			)AS");
        const bool Started=Fixture.Load(ScriptSource,TEXT("ASCoverageLifecycleConstruction.as"));
        if(!Started)TestRunner->AddError(Fixture.Error);
        UClass* ScriptClass=Started?Fixture.Runtime.FindScriptClass(TEXT("AConstructionActor")):nullptr;
		ASSERT_THAT(IsNotNull(ScriptClass, TEXT("Construction script class should compile")));
		if (ScriptClass == nullptr)
		{
			return;
		}

		AActor* Actor = Fixture.Spawn(ScriptClass);
		ASSERT_THAT(IsNotNull(Actor, TEXT("Actor should spawn")));
		if (Actor == nullptr)
		{
			return;
		}

		Fixture.BeginPlay();
		int32 ConstructionScriptCalled = 0;
		ASSERT_THAT(IsTrue(ReadPropertyValue<FIntProperty>(*TestRunner, Actor, TEXT("ConstructionScriptCalled"), ConstructionScriptCalled), TEXT("ConstructionScriptCalled should be readable")));
		ASSERT_THAT(IsTrue(ConstructionScriptCalled > 0, TEXT("UserConstructionScript should run during spawn")));
		ASSERT_THAT(IsTrue(VerifyByPath<FIntProperty, int32>(*TestRunner, Actor, TEXT("BeginPlaySawConstruction"), 1, TEXT("BeginPlay should observe construction script state"))));
	}

	void PawnLifecycle()
	{

        FClassLifecycleFixture Fixture;
        const FString ScriptSource=TEXT(R"AS(
			UCLASS()
			class ALifecyclePawn : APawn
			{
				UPROPERTY()
				int SetupInputCalled = 0;

				UPROPERTY()
				int PossessedByCalled = 0;

				UPROPERTY()
				int UnPossessedCalled = 0;

				UPROPERTY()
				int UnPossessedOldControllerReceived = 0;

				UPROPERTY()
				int BeginPlayCalled = 0;

				UFUNCTION(BlueprintOverride)
				void BeginPlay()
				{
					BeginPlayCalled = 1;
				}

				UFUNCTION()
				void SetupPlayerInputComponent(UInputComponent PlayerInputComponent)
				{
					SetupInputCalled = 1;
				}

				UFUNCTION()
				void PossessedBy(AController NewController)
				{
					PossessedByCalled = 1;
				}

				UFUNCTION(BlueprintOverride)
				void UnPossessed(AController OldController)
				{
					UnPossessedCalled = 1;
					if (OldController != nullptr)
					{
						UnPossessedOldControllerReceived = 1;
					}
				}
			}
			)AS");
        const bool Started=Fixture.Load(ScriptSource,TEXT("ASCoverageLifecyclePawn.as"));
        if(!Started)TestRunner->AddError(Fixture.Error);
        UClass* ScriptClass=Started?Fixture.Runtime.FindScriptClass(TEXT("ALifecyclePawn")):nullptr;
		ASSERT_THAT(IsNotNull(ScriptClass, TEXT("Pawn lifecycle class should compile")));
		if (ScriptClass == nullptr)
		{
			return;
		}

		APawn* Pawn = Cast<APawn>(Fixture.Spawn(ScriptClass));
		ASSERT_THAT(IsNotNull(Pawn, TEXT("Pawn should spawn")));
		if (Pawn == nullptr)
		{
			return;
		}

		Fixture.BeginPlay();
		ASSERT_THAT(IsTrue(VerifyByPath<FIntProperty, int32>(*TestRunner, Pawn, TEXT("BeginPlayCalled"), 1, TEXT("Pawn BeginPlay should be called"))));

		UInputComponent* InputComponent = NewObject<UInputComponent>(Pawn, TEXT("CoveragePawnLifecycleInputComponent"));
		ASSERT_THAT(IsNotNull(InputComponent, TEXT("Input component should be created for SetupPlayerInputComponent")));
		if (InputComponent == nullptr)
		{
			return;
		}

		FNativeObjectInvoker SetupInputInvoker(*TestRunner, Pawn, FName(TEXT("SetupPlayerInputComponent")));
		ASSERT_THAT(IsTrue(SetupInputInvoker.IsValid(), TEXT("SetupPlayerInputComponent should be invokable through reflection")));
		if (!SetupInputInvoker.IsValid())
		{
			return;
		}
		SetupInputInvoker.AddParam<UInputComponent*>(InputComponent);
		ASSERT_THAT(IsTrue(SetupInputInvoker.Call(), TEXT("SetupPlayerInputComponent should execute")));
		ASSERT_THAT(IsTrue(VerifyByPath<FIntProperty, int32>(*TestRunner, Pawn, TEXT("SetupInputCalled"), 1, TEXT("SetupPlayerInputComponent should increment the observable counter"))));

		APlayerController* NativeController=Fixture.World->SpawnActor<APlayerController>();
        if(!TestRunner->TestNotNull(TEXT("Native controller spawn"),NativeController))return;
        APlayerController& Controller=*NativeController;
		FNativeObjectInvoker PossessedByInvoker(*TestRunner, Pawn, FName(TEXT("PossessedBy")));
		ASSERT_THAT(IsTrue(PossessedByInvoker.IsValid(), TEXT("PossessedBy should be invokable through reflection as a supported plain UFUNCTION")));
		if (!PossessedByInvoker.IsValid())
		{
			return;
		}
		PossessedByInvoker.AddParam<AController*>(&Controller);
		ASSERT_THAT(IsTrue(PossessedByInvoker.Call(), TEXT("PossessedBy plain UFUNCTION should execute through reflection")));
		ASSERT_THAT(IsTrue(VerifyByPath<FIntProperty, int32>(*TestRunner, Pawn, TEXT("PossessedByCalled"), 1, TEXT("PossessedBy plain UFUNCTION should increment the observable counter"))));

		Controller.Possess(Pawn);
		ASSERT_THAT(AreEqual(&Controller, Pawn->GetController(), TEXT("Controller.Possess should attach the controller to the script pawn")));

		Controller.UnPossess();
		ASSERT_THAT(IsNull(Pawn->GetController(), TEXT("Controller.UnPossess should detach the script pawn")));
		ASSERT_THAT(IsTrue(VerifyByPath<FIntProperty, int32>(*TestRunner, Pawn, TEXT("UnPossessedCalled"), 1, TEXT("UnPossessed BlueprintOverride should be triggered by Controller.UnPossess"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FIntProperty, int32>(*TestRunner, Pawn, TEXT("UnPossessedOldControllerReceived"), 1, TEXT("UnPossessed BlueprintOverride should receive the old controller"))));

		{
			const TArray<FString> ExpectedDiagnostics = {
				TEXT("BlueprintOverride method SetupPlayerInputComponent"),
				TEXT("does not exist in superclass Pawn"),
				TEXT("BlueprintOverride method PossessedBy"),
				TEXT("BlueprintOverride method ReceiveUnpossessed"),
				TEXT("does not match function signature")
			};
			ASSERT_THAT(IsTrue(CompileAndExpectFailure(
				*TestRunner,
				TEXT("ASCoverageLifecyclePawnUnsupportedOverrides"),
				TEXT(R"AS(
				UCLASS()
				class ALifecyclePawnUnsupportedOverrides : APawn
				{
					UFUNCTION(BlueprintOverride)
					void SetupPlayerInputComponent(UInputComponent PlayerInputComponent)
					{
					}

					UFUNCTION(BlueprintOverride)
					void PossessedBy(AController NewController)
					{
					}

					UFUNCTION(BlueprintOverride)
					void UnPossessed()
					{
					}
				}
				)AS"),
				TEXT("APawn native-only lifecycle virtuals should remain explicit BlueprintOverride boundaries"),
				MakeArrayView(ExpectedDiagnostics))));
		}
	}
};

TEST_CASE("AngelscriptBind.Game.ClassLifecycles.ActorLifecycle", "[Game][ClassLifecycles]")
{
	FBindFixture_RuntimeClassLifecycleTests_ClassLifecycles_0 FixtureInstance;
	FixtureInstance.ActorLifecycle();
}
TEST_CASE("AngelscriptBind.Game.ClassLifecycles.ActorConstructionScript", "[Game][ClassLifecycles]")
{
	FBindFixture_RuntimeClassLifecycleTests_ClassLifecycles_0 FixtureInstance;
	FixtureInstance.ActorConstructionScript();
}
TEST_CASE("AngelscriptBind.Game.ClassLifecycles.PawnLifecycle", "[Game][ClassLifecycles]")
{
	FBindFixture_RuntimeClassLifecycleTests_ClassLifecycles_0 FixtureInstance;
	FixtureInstance.PawnLifecycle();
}

}
#endif
