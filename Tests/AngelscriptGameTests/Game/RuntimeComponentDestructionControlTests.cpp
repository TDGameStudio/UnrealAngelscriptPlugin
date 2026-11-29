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
#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Guid.h"
#include "Misc/Paths.h"
#include "UObject/Class.h"
#include "UObject/StrongObjectPtr.h"
#include "UObject/UnrealType.h"

#if WITH_ANGELSCRIPT_TESTS
namespace AngelscriptComponentDestructionControlTests
{
    struct FComponentDestructionFixture
    {
        const FString Id=FGuid::NewGuid().ToString(EGuidFormats::Digits);
        const FString Root=FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("AgentTemp/ue-integration/component-destruction-controls")/Id);
        FAngelscriptRuntime Runtime;
        TStrongObjectPtr<UGameInstance> Instance;
        UWorld* World=nullptr;
        FString Error;
        bool Load(const FString& Source,const TCHAR* Filename)
        {
            if(!IFileManager::Get().MakeDirectory(*Root,true)||!FFileHelper::SaveStringToFile(Source,*(Root/Filename)))
            {Error=TEXT("Could not write old component source");return false;}
            FAngelscriptRuntimeStartupRequest Request{true,true};Request.SourceRoots.Add(Root);
            Request.ScriptPackageName=TEXT("/Script/ASComponentDestructionControl_")+Id;
            Runtime.Start(Request);Error=Runtime.GetDiagnostic();return Runtime.IsReady();
        }
        bool CreateWorld()
        {
            if(World)return true;
            if(!GEngine){Error=TEXT("Missing engine");return false;}
            Instance.Reset(NewObject<UGameInstance>(GEngine));
            AngelscriptBindTests::InitializeHeadlessStandalone(Instance, FName(*(TEXT("ASComponentDestructionControl_")+Id)),GetTransientPackage());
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
        ~FComponentDestructionFixture()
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
    struct FComponentDestructionWorld
    {
        FComponentDestructionFixture& Fixture;
        explicit FComponentDestructionWorld(FComponentDestructionFixture& In):Fixture(In){}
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
        FComponentDestructionFixture Candidate;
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

    const TCHAR* ControlSource=TEXT(R"AS(
UCLASS()
class UDestructionControlComponent : USceneComponent
{
    UPROPERTY() int TickCount = 0;
    UPROPERTY() int EndCount = 0;
    UPROPERTY() bool EndWasDestroyed = false;
    UPROPERTY() bool DyingInEnd = false;
    UFUNCTION(BlueprintOverride)
    void Tick(float DeltaTime) { TickCount++; }
    UFUNCTION(BlueprintOverride)
    void EndPlay(EEndPlayReason Reason)
    {
        EndCount++;
        EndWasDestroyed = Reason == EEndPlayReason::Destroyed;
        DyingInEnd = IsBeingDestroyed();
    }
}
UCLASS()
class ADestructionControlActor : AActor
{
    UPROPERTY(DefaultComponent, RootComponent) USceneComponent Root;
    UPROPERTY(DefaultComponent, Attach=Root) UDestructionControlComponent Parent;
    UPROPERTY(DefaultComponent, Attach=Parent) UDestructionControlComponent Child;
    UPROPERTY() bool ParentDying = false;
    UPROPERTY() bool ChildDying = false;
    UPROPERTY() bool ChildOnRoot = false;
    UPROPERTY() bool AttachReturned = false;
    UPROPERTY() FVector SeenRelative;
    UFUNCTION() void DestroyPlain() { Parent.DestroyComponent(); RecordState(); }
    UFUNCTION() void DestroyPromote() { Parent.DestroyComponent(true); RecordState(); }
    void RecordState()
    {
        ParentDying = Parent.IsBeingDestroyed();
        ChildDying = Child.IsBeingDestroyed();
        ChildOnRoot = Child.GetAttachParent() == Root;
    }
    UFUNCTION() void AttachKeepWorld()
    {
        AttachReturned = Child.AttachToComponent(Root, NAME_None,
            EAttachmentRule::KeepWorld,EAttachmentRule::KeepWorld,EAttachmentRule::KeepWorld,false);
        SeenRelative = Child.RelativeLocation;
    }
    UFUNCTION() void AttachKeepRelative()
    {
        AttachReturned = Child.AttachToComponent(Root, NAME_None,
            EAttachmentRule::KeepRelative,EAttachmentRule::KeepRelative,EAttachmentRule::KeepRelative,false);
        SeenRelative = Child.RelativeLocation;
    }
    UFUNCTION() void AttachSnap()
    {
        AttachReturned = Child.AttachToComponent(Root, NAME_None,
            EAttachmentRule::SnapToTarget,EAttachmentRule::SnapToTarget,EAttachmentRule::SnapToTarget,false);
        SeenRelative = Child.RelativeLocation;
    }
    UFUNCTION() void DetachKeepWorld()
    {
        Child.DetachFromComponent(EDetachmentRule::KeepWorld,EDetachmentRule::KeepWorld,EDetachmentRule::KeepWorld,false);
        SeenRelative = Child.RelativeLocation;
    }
    UFUNCTION() void DetachKeepRelative()
    {
        Child.DetachFromComponent(EDetachmentRule::KeepRelative,EDetachmentRule::KeepRelative,EDetachmentRule::KeepRelative,false);
        SeenRelative = Child.RelativeLocation;
    }
}
)AS");
    struct FProbes
    {
        AActor* Actor=nullptr;
        USceneComponent* Root=nullptr;
        USceneComponent* Parent=nullptr;
        USceneComponent* Child=nullptr;
    };
    bool LoadProbes(FAutomationTestBase& Test,FComponentDestructionFixture& Fixture,FProbes& Out)
    {
        if(!Fixture.Load(ControlSource,TEXT("ComponentDestructionControls.as"))){Test.AddError(Fixture.Error);return false;}
        Out.Actor=Fixture.Spawn(Fixture.Runtime.FindScriptClass(TEXT("ADestructionControlActor")));
        if(!Test.TestNotNull(TEXT("Native spawned control actor"),Out.Actor))return false;
        UObject* Value=nullptr;
        if(!ReadObjectByPath(Test,Out.Actor,TEXT("Root"),Value,TEXT("Root property")))return false;
        Out.Root=Cast<USceneComponent>(Value);
        if(!ReadObjectByPath(Test,Out.Actor,TEXT("Parent"),Value,TEXT("Parent property")))return false;
        Out.Parent=Cast<USceneComponent>(Value);
        if(!ReadObjectByPath(Test,Out.Actor,TEXT("Child"),Value,TEXT("Child property")))return false;
        Out.Child=Cast<USceneComponent>(Value);
        if(!Test.TestNotNull(TEXT("Root component"),Out.Root)||!Test.TestNotNull(TEXT("Parent component"),Out.Parent)||!Test.TestNotNull(TEXT("Child component"),Out.Child))return false;
        Fixture.BeginPlay();return true;
    }
    bool Call(FAutomationTestBase& Test,AActor* Actor,const TCHAR* Name)
    {return Test.TestTrue(Name,FNativeVoidInvoker(Test,Actor,FName(Name)).Call());}
    void SeedTransforms(FProbes& Probes)
    {
        Probes.Root->SetWorldTransform(FTransform(FRotator(10,20,30),FVector(100,200,300),FVector(2)));
        Probes.Parent->SetRelativeTransform(FTransform(FRotator(5,15,25),FVector(11,22,33),FVector(1)));
        Probes.Child->SetRelativeTransform(FTransform(FRotator(3,13,23),FVector(4,8,12),FVector(1.5,0.75,2.5)));
    }
    void ExpectRelativeRead(FAutomationTestBase& Test,FProbes& Probes)
    {
        FVector Seen;
        if(ReadStructByPath(Test,Probes.Actor,TEXT("SeenRelative"),Seen,TEXT("Script FVector result")))
            Test.TestTrue(TEXT("Script readonly property reads actual native storage"),Seen.Equals(Probes.Child->GetRelativeLocation(),0.001));
    }
struct FBindFixture_RuntimeComponentDestructionControlTests_ComponentDestructionControls_0 : ::AngelscriptBindTest::FBindTestFixtureBase
{
	using ComponentDestructionControls = FBindFixture_RuntimeComponentDestructionControlTests_ComponentDestructionControls_0;

    void RepeatedDestructionEndsOnceAndStopsTick()
    {
        FComponentDestructionFixture Fixture;FProbes P;if(!LoadProbes(*TestRunner,Fixture,P))return;
        Fixture.TickWorld(0.1f,4);
        int32 Before=0;if(!GetByPath<FIntProperty>(*TestRunner,P.Parent,TEXT("TickCount"),Before))return;
        ASSERT_THAT(IsTrue(Before>0));
        ASSERT_THAT(IsTrue(Call(*TestRunner,P.Actor,TEXT("DestroyPlain"))));
        ASSERT_THAT(IsTrue(Call(*TestRunner,P.Actor,TEXT("DestroyPlain"))));
        Fixture.TickWorld(0.1f,4);
        ASSERT_THAT(IsTrue(ExpectIntByPath(*TestRunner,P.Parent,TEXT("TickCount"),Before,TEXT("Destroyed component receives no further native World ticks"))));
        ASSERT_THAT(IsTrue(ExpectIntByPath(*TestRunner,P.Parent,TEXT("EndCount"),1,TEXT("Repeated plain destruction ends play once"))));
        ASSERT_THAT(IsTrue(ExpectBoolByPath(*TestRunner,P.Parent,TEXT("EndWasDestroyed"),true,TEXT("Native destroyed EndPlay reason"))));
        ASSERT_THAT(IsTrue(ExpectBoolByPath(*TestRunner,P.Parent,TEXT("DyingInEnd"),true,TEXT("Native destroying state visible during EndPlay"))));
        ASSERT_THAT(IsTrue(ExpectBoolByPath(*TestRunner,P.Actor,TEXT("ParentDying"),true,TEXT("Script destroying state after return"))));
        ASSERT_THAT(IsTrue(P.Parent->IsBeingDestroyed()));ASSERT_THAT(IsFalse(P.Parent->IsRegistered()));
        ASSERT_THAT(IsFalse(P.Actor->GetComponents().Contains(P.Parent)));
    }
    void PromotedChildPreservesWorldTransformAndTick()
    {
        FComponentDestructionFixture Fixture;FProbes P;if(!LoadProbes(*TestRunner,Fixture,P))return;
        SeedTransforms(P);Fixture.TickWorld(0.1f,2);
        const FTransform Before=P.Child->GetComponentTransform();int32 BeforeTicks=0;
        if(!GetByPath<FIntProperty>(*TestRunner,P.Child,TEXT("TickCount"),BeforeTicks))return;
        ASSERT_THAT(IsTrue(Call(*TestRunner,P.Actor,TEXT("DestroyPromote"))));
        ASSERT_THAT(AreEqual(P.Root,P.Child->GetAttachParent()));
        ASSERT_THAT(IsTrue(P.Child->GetComponentTransform().Equals(Before,0.001)));
        ASSERT_THAT(IsTrue(ExpectBoolByPath(*TestRunner,P.Actor,TEXT("ChildOnRoot"),true,TEXT("Script GetAttachParent identity"))));
        ASSERT_THAT(IsTrue(ExpectBoolByPath(*TestRunner,P.Actor,TEXT("ChildDying"),false,TEXT("Promoted child is alive"))));
        ASSERT_THAT(IsFalse(P.Child->IsBeingDestroyed()));ASSERT_THAT(IsTrue(P.Child->IsRegistered()));
        ASSERT_THAT(IsTrue(P.Actor->GetComponents().Contains(P.Child)));
        ASSERT_THAT(IsTrue(ExpectIntByPath(*TestRunner,P.Parent,TEXT("EndCount"),1,TEXT("Parent ends once"))));
        ASSERT_THAT(IsTrue(ExpectIntByPath(*TestRunner,P.Child,TEXT("EndCount"),0,TEXT("Child does not end during promotion"))));
        ASSERT_THAT(IsTrue(P.Parent->IsBeingDestroyed()));ASSERT_THAT(IsFalse(P.Parent->IsRegistered()));
        Fixture.TickWorld(0.1f,3);int32 AfterTicks=0;
        if(GetByPath<FIntProperty>(*TestRunner,P.Child,TEXT("TickCount"),AfterTicks)){ASSERT_THAT(IsTrue(AfterTicks>BeforeTicks));}
        ASSERT_THAT(IsTrue(P.Child->GetComponentTransform().Equals(Before,0.001)));
    }
    void AttachmentRulesPreserveRotationAndScale()
    {
        FComponentDestructionFixture Fixture;FProbes P;if(!LoadProbes(*TestRunner,Fixture,P))return;
        for(int32 Rule=0;Rule<3;++Rule)
        {
            P.Child->AttachToComponent(P.Parent,FAttachmentTransformRules::KeepRelativeTransform);
            SeedTransforms(P);const FTransform WorldBefore=P.Child->GetComponentTransform(),RelativeBefore=P.Child->GetRelativeTransform();
            const TCHAR* Function=Rule==0?TEXT("AttachKeepWorld"):Rule==1?TEXT("AttachKeepRelative"):TEXT("AttachSnap");
            ASSERT_THAT(IsTrue(Call(*TestRunner,P.Actor,Function)));
            ASSERT_THAT(IsTrue(ExpectBoolByPath(*TestRunner,P.Actor,TEXT("AttachReturned"),true,TEXT("Native K2 attachment result"))));
            ASSERT_THAT(AreEqual(P.Root,P.Child->GetAttachParent()));ExpectRelativeRead(*TestRunner,P);
            if(Rule==0){ASSERT_THAT(IsTrue(P.Child->GetComponentTransform().Equals(WorldBefore,0.001)));}
            else if(Rule==1){ASSERT_THAT(IsTrue(P.Child->GetRelativeTransform().Equals(RelativeBefore,0.001)));}
            else
            {
                ASSERT_THAT(IsTrue(P.Child->GetRelativeTransform().Equals(FTransform::Identity,0.001)));
                ASSERT_THAT(IsTrue(P.Child->GetComponentTransform().Equals(P.Root->GetComponentTransform(),0.001)));
            }
        }
    }
    void DetachmentRulesAndRepeatedDetach()
    {
        FComponentDestructionFixture Fixture;FProbes P;if(!LoadProbes(*TestRunner,Fixture,P))return;
        for(int32 Rule=0;Rule<2;++Rule)
        {
            P.Child->AttachToComponent(P.Parent,FAttachmentTransformRules::KeepRelativeTransform);SeedTransforms(P);
            const FTransform Expected=Rule==0?P.Child->GetComponentTransform():P.Child->GetRelativeTransform();
            const TCHAR* Function=Rule==0?TEXT("DetachKeepWorld"):TEXT("DetachKeepRelative");
            ASSERT_THAT(IsTrue(Call(*TestRunner,P.Actor,Function)));ASSERT_THAT(IsNull(P.Child->GetAttachParent()));
            ASSERT_THAT(IsTrue(P.Child->GetComponentTransform().Equals(Expected,0.001)));ExpectRelativeRead(*TestRunner,P);
            ASSERT_THAT(IsTrue(Call(*TestRunner,P.Actor,Function)));ASSERT_THAT(IsNull(P.Child->GetAttachParent()));
            ASSERT_THAT(IsTrue(P.Child->GetComponentTransform().Equals(Expected,0.001)));
        }
    }
    void RelativeLocationRejectsDirectWrite()
    {
        const auto* Property=FindFProperty<FStructProperty>(USceneComponent::StaticClass(),TEXT("RelativeLocation"));
        ASSERT_THAT(IsNotNull(Property));if(!Property)return;
        ASSERT_THAT(IsTrue(Property->HasAnyPropertyFlags(CPF_BlueprintReadOnly)));
        ASSERT_THAT(IsTrue(Property->Struct==TBaseStructure<FVector>::Get()));
        ASSERT_THAT(IsTrue(RejectOriginalSource(*TestRunner,TEXT("RelativeLocationReadOnly"),TEXT(R"AS(
UCLASS()
class ARelativeLocationWriteActor : AActor
{
    UPROPERTY(DefaultComponent, RootComponent) USceneComponent Root;
    UFUNCTION() void WriteLocation() { Root.RelativeLocation = FVector(1.0,2.0,3.0); }
}
)AS"),{TEXT("assignment-requires-modifiable-lvalue")},false)));
    }
};

TEST_CASE("AngelscriptBind.Game.ComponentDestructionControls.RepeatedDestructionEndsOnceAndStopsTick", "[Game][ComponentDestructionControls]")
{
	FBindFixture_RuntimeComponentDestructionControlTests_ComponentDestructionControls_0 FixtureInstance;
	FixtureInstance.RepeatedDestructionEndsOnceAndStopsTick();
}
TEST_CASE("AngelscriptBind.Game.ComponentDestructionControls.PromotedChildPreservesWorldTransformAndTick", "[Game][ComponentDestructionControls]")
{
	FBindFixture_RuntimeComponentDestructionControlTests_ComponentDestructionControls_0 FixtureInstance;
	FixtureInstance.PromotedChildPreservesWorldTransformAndTick();
}
TEST_CASE("AngelscriptBind.Game.ComponentDestructionControls.AttachmentRulesPreserveRotationAndScale", "[Game][ComponentDestructionControls]")
{
	FBindFixture_RuntimeComponentDestructionControlTests_ComponentDestructionControls_0 FixtureInstance;
	FixtureInstance.AttachmentRulesPreserveRotationAndScale();
}
TEST_CASE("AngelscriptBind.Game.ComponentDestructionControls.DetachmentRulesAndRepeatedDetach", "[Game][ComponentDestructionControls]")
{
	FBindFixture_RuntimeComponentDestructionControlTests_ComponentDestructionControls_0 FixtureInstance;
	FixtureInstance.DetachmentRulesAndRepeatedDetach();
}
TEST_CASE("AngelscriptBind.Game.ComponentDestructionControls.RelativeLocationRejectsDirectWrite", "[Game][ComponentDestructionControls]")
{
	FBindFixture_RuntimeComponentDestructionControlTests_ComponentDestructionControls_0 FixtureInstance;
	FixtureInstance.RelativeLocationRejectsDirectWrite();
}

}
#endif
