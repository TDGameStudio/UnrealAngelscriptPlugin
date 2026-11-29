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
namespace AngelscriptClassLifecycleControlTests
{
    struct FClassLifecycleFixture
    {
        const FString Id=FGuid::NewGuid().ToString(EGuidFormats::Digits);
        const FString Root=FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("AgentTemp/ue-integration/class-lifecycle-controls")/Id);
        FAngelscriptRuntime Runtime;
        TStrongObjectPtr<UGameInstance> Instance;
        UWorld* World=nullptr;
        FString Error;
        bool Load(const FString& Source,const TCHAR* Filename)
        {
            if(!IFileManager::Get().MakeDirectory(*Root,true)||!FFileHelper::SaveStringToFile(Source,*(Root/Filename)))
            {Error=TEXT("Could not write old component source");return false;}
            FAngelscriptRuntimeStartupRequest Request{true,true};Request.SourceRoots.Add(Root);
            Request.ScriptPackageName=TEXT("/Script/ASClassLifecycleControl_")+Id;
            Runtime.Start(Request);Error=Runtime.GetDiagnostic();return Runtime.IsReady();
        }
        bool CreateWorld()
        {
            if(World)return true;
            if(!GEngine){Error=TEXT("Missing engine");return false;}
            Instance.Reset(NewObject<UGameInstance>(GEngine));
            AngelscriptBindTests::InitializeHeadlessStandalone(Instance, FName(*(TEXT("ASClassLifecycleControl_")+Id)),GetTransientPackage());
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


    const TCHAR* ActorSource=TEXT(R"AS(
UCLASS()
class AActorLifeProbe : AActor
{
    UPROPERTY(DefaultComponent,RootComponent) USceneComponent Root;
    UPROPERTY() int Input = 1;
    UPROPERTY() int ConstructionOutput = 0;
    UPROPERTY() int ConstructionCount = 0;
    UPROPERTY() int BeginCount = 0;
    UPROPERTY() int BeginSawOutput = 0;
    UPROPERTY() int TickCount = 0;
    UPROPERTY() float DeltaTotal = 0.0f;
    UPROPERTY() int EndCount = 0;
    UPROPERTY() int DestroyedCount = 0;
    UPROPERTY() int Order = 0;
    UPROPERTY() int ConstructionOrder = 0;
    UPROPERTY() int BeginOrder = 0;
    UPROPERTY() int EndOrder = 0;
    UPROPERTY() int DestroyedOrder = 0;
    UPROPERTY() bool EndWasDestroyed = false;
    UPROPERTY() bool EndWasQuit = false;
    UPROPERTY() bool EndSeenInDestroyed = false;
    UFUNCTION(BlueprintOverride) void UserConstructionScript()
    {ConstructionCount++;ConstructionOutput=Input*6;ConstructionOrder=++Order;}
    UFUNCTION(BlueprintOverride) void BeginPlay()
    {BeginCount++;BeginSawOutput=ConstructionOutput;BeginOrder=++Order;}
    UFUNCTION(BlueprintOverride) void Tick(float DeltaSeconds)
    {TickCount++;DeltaTotal+=DeltaSeconds;}
    UFUNCTION(BlueprintOverride) void EndPlay(EEndPlayReason Reason)
    {EndCount++;EndWasDestroyed=Reason==EEndPlayReason::Destroyed;EndWasQuit=Reason==EEndPlayReason::Quit;EndOrder=++Order;}
    UFUNCTION(BlueprintOverride) void Destroyed()
    {DestroyedCount++;EndSeenInDestroyed=EndCount==1;DestroyedOrder=++Order;}
}
)AS");
    const TCHAR* PawnSource=TEXT(R"AS(
UCLASS()
class APawnLifeProbe : APawn
{
    UPROPERTY() int BeginCount = 0;
    UPROPERTY() int PossessedCount = 0;
    UPROPERTY() int UnpossessedCount = 0;
    UPROPERTY() int PlainPossessedByCount = 0;
    UPROPERTY() AController LastNew;
    UPROPERTY() AController LastOld;
    UFUNCTION(BlueprintOverride) void BeginPlay(){BeginCount++;}
    UFUNCTION(BlueprintOverride) void Possessed(AController NewController)
    {PossessedCount++;LastNew=NewController;}
    UFUNCTION(BlueprintOverride) void Unpossessed(AController OldController)
    {UnpossessedCount++;LastOld=OldController;}
    UFUNCTION() void PossessedBy(AController NewController){PlainPossessedByCount++;}
}
)AS");
    UClass* LoadClass(FAutomationTestBase& Test,FClassLifecycleFixture& Fixture,const TCHAR* Source,const TCHAR* Name)
    {
        if(!Fixture.Load(Source,TEXT("ClassLifecycleControl.as"))){Test.AddError(Fixture.Error);return nullptr;}
        auto* Class=Fixture.Runtime.FindScriptClass(Name);Test.TestNotNull(TEXT("Published lifecycle class"),Class);return Class;
    }
    bool Int(FAutomationTestBase& Test,UObject* Object,const TCHAR* Name,int32 Expected)
    {return ExpectIntByPath(Test,Object,Name,Expected,Name);}
    bool Bool(FAutomationTestBase& Test,UObject* Object,const TCHAR* Name,bool Expected)
    {return ExpectBoolByPath(Test,Object,Name,Expected,Name);}
    bool ObjectIs(FAutomationTestBase& Test,UObject* Object,const TCHAR* Name,UObject* Expected)
    {UObject* Actual=nullptr;return ReadObjectByPath(Test,Object,Name,Actual,Name)&&Test.TestTrue(Name,Actual==Expected);}
    bool NativeFloat(FAutomationTestBase& Test,UObject* Object,const TCHAR* Name,double& Out)
    {
        const auto* Property=FindFProperty<FNumericProperty>(Object->GetClass(),Name);
        if(!Test.TestNotNull(Name,Property)||!Test.TestTrue(Name,Property->IsFloatingPoint()))return false;
        Out=Property->GetFloatingPointPropertyValue(Property->ContainerPtrToValuePtr<void>(Object));return true;
    }
struct FBindFixture_RuntimeClassLifecycleControlTests_ClassLifecycleControls_0 : ::AngelscriptBindTest::FBindTestFixtureBase
{
	using ClassLifecycleControls = FBindFixture_RuntimeClassLifecycleControlTests_ClassLifecycleControls_0;

    void RealWorldTickAndDestroyDispatchOrderedCallbacksOnce()
    {
        FClassLifecycleFixture Fixture;auto* Class=LoadClass(*TestRunner,Fixture,ActorSource,TEXT("AActorLifeProbe"));if(!Class)return;
        auto* Actor=Fixture.Spawn(Class);ASSERT_THAT(IsNotNull(Actor));if(!Actor)return;
        ASSERT_THAT(IsTrue(Int(*TestRunner,Actor,TEXT("BeginCount"),0)));Fixture.BeginPlay();
        ASSERT_THAT(IsTrue(Int(*TestRunner,Actor,TEXT("BeginCount"),1)));ASSERT_THAT(IsTrue(Actor->HasActorBegunPlay()));
        Actor->PrimaryActorTick.TickInterval=0.0f;Fixture.TickWorld(0.125f,4);
        ASSERT_THAT(IsTrue(Int(*TestRunner,Actor,TEXT("TickCount"),4)));double Total=0;
        ASSERT_THAT(IsTrue(NativeFloat(*TestRunner,Actor,TEXT("DeltaTotal"),Total)));ASSERT_THAT(IsNear(0.5,Total,0.000001));
        ASSERT_THAT(IsTrue(Actor->Destroy()));
        ASSERT_THAT(IsTrue(Int(*TestRunner,Actor,TEXT("EndCount"),1)));ASSERT_THAT(IsTrue(Int(*TestRunner,Actor,TEXT("DestroyedCount"),1)));
        ASSERT_THAT(IsTrue(Bool(*TestRunner,Actor,TEXT("EndWasDestroyed"),true)));ASSERT_THAT(IsTrue(Bool(*TestRunner,Actor,TEXT("EndSeenInDestroyed"),true)));
        int32 End=0,Destroyed=0;ASSERT_THAT(IsTrue(GetByPath<FIntProperty>(*TestRunner,Actor,TEXT("EndOrder"),End)));ASSERT_THAT(IsTrue(GetByPath<FIntProperty>(*TestRunner,Actor,TEXT("DestroyedOrder"),Destroyed)));
        ASSERT_THAT(IsTrue(End<Destroyed));ASSERT_THAT(IsTrue(Actor->IsActorBeingDestroyed()));
        Fixture.TickWorld(0.125f,2);ASSERT_THAT(IsTrue(Int(*TestRunner,Actor,TEXT("TickCount"),4)));
        ASSERT_THAT(IsTrue(Int(*TestRunner,Actor,TEXT("EndCount"),1)));ASSERT_THAT(IsTrue(Int(*TestRunner,Actor,TEXT("DestroyedCount"),1)));
    }
    void DeferredSpawnConstructsBeforeBeginPlayAndSeesNativeInput()
    {
        FClassLifecycleFixture Fixture;auto* Class=LoadClass(*TestRunner,Fixture,ActorSource,TEXT("AActorLifeProbe"));if(!Class||!Fixture.CreateWorld())return;
        Fixture.BeginPlay();auto* Actor=Fixture.World->SpawnActorDeferred<AActor>(Class,FTransform::Identity,nullptr,nullptr,ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
        ASSERT_THAT(IsNotNull(Actor));if(!Actor)return;
        ASSERT_THAT(IsTrue(Int(*TestRunner,Actor,TEXT("ConstructionCount"),0)));ASSERT_THAT(IsTrue(Int(*TestRunner,Actor,TEXT("BeginCount"),0)));ASSERT_THAT(IsFalse(Actor->HasActorBegunPlay()));
        const auto* Input=FindFProperty<FIntProperty>(Actor->GetClass(),TEXT("Input"));ASSERT_THAT(IsNotNull(Input));if(!Input)return;Input->SetPropertyValue_InContainer(Actor,7);
        Actor->FinishSpawning(FTransform::Identity);
        ASSERT_THAT(IsTrue(Int(*TestRunner,Actor,TEXT("ConstructionCount"),1)));ASSERT_THAT(IsTrue(Int(*TestRunner,Actor,TEXT("ConstructionOutput"),42)));
        ASSERT_THAT(IsTrue(Int(*TestRunner,Actor,TEXT("BeginCount"),1)));ASSERT_THAT(IsTrue(Int(*TestRunner,Actor,TEXT("BeginSawOutput"),42)));ASSERT_THAT(IsTrue(Actor->HasActorBegunPlay()));
        int32 Construction=0,Begin=0;ASSERT_THAT(IsTrue(GetByPath<FIntProperty>(*TestRunner,Actor,TEXT("ConstructionOrder"),Construction)));ASSERT_THAT(IsTrue(GetByPath<FIntProperty>(*TestRunner,Actor,TEXT("BeginOrder"),Begin)));ASSERT_THAT(IsTrue(Construction<Begin));
    }
    void PawnPossessionUsesExactControllersAndKeepsPlainMethodDistinct()
    {
        FClassLifecycleFixture Fixture;auto* Class=LoadClass(*TestRunner,Fixture,PawnSource,TEXT("APawnLifeProbe"));if(!Class)return;
        auto* Pawn=Cast<APawn>(Fixture.Spawn(Class));ASSERT_THAT(IsNotNull(Pawn));if(!Pawn)return;Fixture.BeginPlay();
        ASSERT_THAT(IsTrue(Int(*TestRunner,Pawn,TEXT("BeginCount"),1)));
        APlayerController* Controllers[2]={Fixture.World->SpawnActor<APlayerController>(),Fixture.World->SpawnActor<APlayerController>()};
        for(int32 Index=0;Index<2;++Index)
        {
            auto* Controller=Controllers[Index];ASSERT_THAT(IsNotNull(Controller));if(!Controller)return;
            Controller->Possess(Pawn);ASSERT_THAT(AreEqual(static_cast<AController*>(Controller),Pawn->GetController()));ASSERT_THAT(AreEqual(Pawn,Controller->GetPawn()));
            ASSERT_THAT(IsTrue(Int(*TestRunner,Pawn,TEXT("PossessedCount"),Index+1)));ASSERT_THAT(IsTrue(ObjectIs(*TestRunner,Pawn,TEXT("LastNew"),Controller)));
            ASSERT_THAT(IsTrue(Int(*TestRunner,Pawn,TEXT("PlainPossessedByCount"),0)));
            Controller->UnPossess();ASSERT_THAT(IsNull(Pawn->GetController()));ASSERT_THAT(IsNull(Controller->GetPawn()));
            ASSERT_THAT(IsTrue(Int(*TestRunner,Pawn,TEXT("UnpossessedCount"),Index+1)));ASSERT_THAT(IsTrue(ObjectIs(*TestRunner,Pawn,TEXT("LastOld"),Controller)));
        }
        FNativeObjectInvoker Plain(*TestRunner,Pawn,FName(TEXT("PossessedBy")));ASSERT_THAT(IsTrue(Plain.IsValid()));Plain.AddParam<AController*>(Controllers[0]);ASSERT_THAT(IsTrue(Plain.Call()));
        ASSERT_THAT(IsTrue(Int(*TestRunner,Pawn,TEXT("PlainPossessedByCount"),1)));ASSERT_THAT(IsTrue(Int(*TestRunner,Pawn,TEXT("PossessedCount"),2)));ASSERT_THAT(IsTrue(Int(*TestRunner,Pawn,TEXT("UnpossessedCount"),2)));
    }
    void WorldQuitEndsPlayOnceWithoutDestroyingActor()
    {
        FClassLifecycleFixture Fixture;auto* Class=LoadClass(*TestRunner,Fixture,ActorSource,TEXT("AActorLifeProbe"));if(!Class)return;
        auto* Actor=Fixture.Spawn(Class);ASSERT_THAT(IsNotNull(Actor));if(!Actor)return;Fixture.BeginPlay();
        ASSERT_THAT(IsTrue(Fixture.World->EndPlay(EEndPlayReason::Quit)));ASSERT_THAT(IsFalse(Fixture.World->HasBegunPlay()));
        ASSERT_THAT(IsTrue(Int(*TestRunner,Actor,TEXT("EndCount"),1)));ASSERT_THAT(IsTrue(Bool(*TestRunner,Actor,TEXT("EndWasQuit"),true)));
        ASSERT_THAT(IsTrue(Bool(*TestRunner,Actor,TEXT("EndWasDestroyed"),false)));ASSERT_THAT(IsTrue(Int(*TestRunner,Actor,TEXT("DestroyedCount"),0)));ASSERT_THAT(IsFalse(Actor->IsActorBeingDestroyed()));
        ASSERT_THAT(IsFalse(Fixture.World->EndPlay(EEndPlayReason::Quit)));ASSERT_THAT(IsTrue(Int(*TestRunner,Actor,TEXT("EndCount"),1)));ASSERT_THAT(IsTrue(Int(*TestRunner,Actor,TEXT("DestroyedCount"),0)));
    }
};

TEST_CASE("AngelscriptBind.Game.ClassLifecycleControls.RealWorldTickAndDestroyDispatchOrderedCallbacksOnce", "[Game][ClassLifecycleControls]")
{
	FBindFixture_RuntimeClassLifecycleControlTests_ClassLifecycleControls_0 FixtureInstance;
	FixtureInstance.RealWorldTickAndDestroyDispatchOrderedCallbacksOnce();
}
TEST_CASE("AngelscriptBind.Game.ClassLifecycleControls.DeferredSpawnConstructsBeforeBeginPlayAndSeesNativeInput", "[Game][ClassLifecycleControls]")
{
	FBindFixture_RuntimeClassLifecycleControlTests_ClassLifecycleControls_0 FixtureInstance;
	FixtureInstance.DeferredSpawnConstructsBeforeBeginPlayAndSeesNativeInput();
}
TEST_CASE("AngelscriptBind.Game.ClassLifecycleControls.PawnPossessionUsesExactControllersAndKeepsPlainMethodDistinct", "[Game][ClassLifecycleControls]")
{
	FBindFixture_RuntimeClassLifecycleControlTests_ClassLifecycleControls_0 FixtureInstance;
	FixtureInstance.PawnPossessionUsesExactControllersAndKeepsPlainMethodDistinct();
}
TEST_CASE("AngelscriptBind.Game.ClassLifecycleControls.WorldQuitEndsPlayOnceWithoutDestroyingActor", "[Game][ClassLifecycleControls]")
{
	FBindFixture_RuntimeClassLifecycleControlTests_ClassLifecycleControls_0 FixtureInstance;
	FixtureInstance.WorldQuitEndsPlayOnceWithoutDestroyingActor();
}

}
#endif
