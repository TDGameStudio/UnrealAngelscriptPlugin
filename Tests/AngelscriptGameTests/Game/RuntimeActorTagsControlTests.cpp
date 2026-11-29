#include "UObject/StructOnScope.h"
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
namespace AngelscriptActorTagsControlTests
{
    struct FActorTagsFixture
    {
        const FString Id=FGuid::NewGuid().ToString(EGuidFormats::Digits);
        const FString Root=FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("AgentTemp/ue-integration/actor-tags-controls")/Id);
        FAngelscriptRuntime Runtime;
        TStrongObjectPtr<UGameInstance> Instance;
        UWorld* World=nullptr;
        FString Error;
        bool Load(const FString& Source,const TCHAR* Filename)
        {
            if(!IFileManager::Get().MakeDirectory(*Root,true)||!FFileHelper::SaveStringToFile(Source,*(Root/Filename)))
            {Error=TEXT("Could not write old component source");return false;}
            FAngelscriptRuntimeStartupRequest Request{true,true};Request.SourceRoots.Add(Root);
            Request.ScriptPackageName=TEXT("/Script/ASActorTagsControls_")+Id;
            Runtime.Start(Request);Error=Runtime.GetDiagnostic();return Runtime.IsReady();
        }
        bool CreateWorld()
        {
            if(World)return true;
            if(!GEngine){Error=TEXT("Missing engine");return false;}
            Instance.Reset(NewObject<UGameInstance>(GEngine));
            AngelscriptBindTests::InitializeHeadlessStandalone(Instance, FName(*(TEXT("ASActorTagsControls_")+Id)),GetTransientPackage());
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
        ~FActorTagsFixture()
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


    FString ActorTagsSource()
    {
        return TEXT(R"AS(
UCLASS() class AActorTagsControl:AActor
{
 UFUNCTION() int Append(FName Tag){Tags.Add(Tag);return Tags.Num();}
 UFUNCTION() FName Read(int Index){return Tags[Index];}
 UFUNCTION() void Write(int Index,FName Tag){Tags[Index]=Tag;}
 UFUNCTION() TArray<FName> Snapshot(){return Tags;}
 UFUNCTION() void CopyFrom(AActor Source){Tags=Source.Tags;}
}
)AS");
    }
    struct FActorTagsProbe
    {
        FActorTagsFixture Fixture;
        AActor* First=nullptr;AActor* Second=nullptr;AActor* Native=nullptr;
    };
struct FBindFixture_RuntimeActorTagsControlTests_ActorTagsControls_0 : ::AngelscriptBindTest::FBindTestFixtureBase
{
	using ActorTagsControls = FBindFixture_RuntimeActorTagsControlTests_ActorTagsControls_0;

    bool Prepare(FActorTagsProbe& Probe)
    {
        if(!Probe.Fixture.Load(ActorTagsSource(),TEXT("ActorTagsControl.as")))
        {TestRunner->AddError(Probe.Fixture.Error);return false;}
        UClass* Class=Probe.Fixture.Runtime.FindScriptClass(TEXT("AActorTagsControl"));
        if(!TestRunner->TestNotNull(TEXT("Actor tag script class"),Class))return false;
        Probe.First=Probe.Fixture.Spawn(Class);Probe.Second=Probe.Fixture.Spawn(Class);Probe.Native=Probe.Fixture.Spawn(AActor::StaticClass());
        return TestRunner->TestNotNull(TEXT("First native-spawned script actor"),Probe.First)&&TestRunner->TestNotNull(TEXT("Second script actor"),Probe.Second)&&TestRunner->TestNotNull(TEXT("Native source actor"),Probe.Native);
    }
    int32 Append(AActor* Actor,FName Value)
    {
        UFunction* Function=Actor->FindFunction(TEXT("Append"));if(!TestRunner->TestNotNull(TEXT("Append function"),Function))return INDEX_NONE;
        const auto* Tag=FindFProperty<FNameProperty>(Function,TEXT("Tag"));const auto* Return=CastField<FIntProperty>(Function->GetReturnProperty());
        if(!TestRunner->TestNotNull(TEXT("Append FName input"),Tag)||!TestRunner->TestNotNull(TEXT("Append integer result"),Return))return INDEX_NONE;
        FStructOnScope Parameters(Function);Tag->SetPropertyValue_InContainer(Parameters.GetStructMemory(),Value);Actor->ProcessEvent(Function,Parameters.GetStructMemory());return Return->GetPropertyValue_InContainer(Parameters.GetStructMemory());
    }
    FName Read(AActor* Actor,int32 Index)
    {
        UFunction* Function=Actor->FindFunction(TEXT("Read"));if(!TestRunner->TestNotNull(TEXT("Read function"),Function))return NAME_None;
        const auto* Input=FindFProperty<FIntProperty>(Function,TEXT("Index"));const auto* Return=CastField<FNameProperty>(Function->GetReturnProperty());
        if(!TestRunner->TestNotNull(TEXT("Read index"),Input)||!TestRunner->TestNotNull(TEXT("Read FName result"),Return))return NAME_None;
        FStructOnScope Parameters(Function);Input->SetPropertyValue_InContainer(Parameters.GetStructMemory(),Index);Actor->ProcessEvent(Function,Parameters.GetStructMemory());return Return->GetPropertyValue_InContainer(Parameters.GetStructMemory());
    }
    bool Write(AActor* Actor,int32 Index,FName Value)
    {
        UFunction* Function=Actor->FindFunction(TEXT("Write"));if(!TestRunner->TestNotNull(TEXT("Write function"),Function))return false;
        const auto* Input=FindFProperty<FIntProperty>(Function,TEXT("Index"));const auto* Tag=FindFProperty<FNameProperty>(Function,TEXT("Tag"));
        if(!TestRunner->TestNotNull(TEXT("Write index"),Input)||!TestRunner->TestNotNull(TEXT("Write FName"),Tag))return false;
        FStructOnScope Parameters(Function);Input->SetPropertyValue_InContainer(Parameters.GetStructMemory(),Index);Tag->SetPropertyValue_InContainer(Parameters.GetStructMemory(),Value);Actor->ProcessEvent(Function,Parameters.GetStructMemory());return true;
    }
    void ScriptAndNativeMutationsShareTheActorArray()
    {
        FActorTagsProbe Probe;ASSERT_THAT(IsTrue(Prepare(Probe)));
        Probe.First->Tags.Add(TEXT("NativeSeed"));ASSERT_THAT(AreEqual(FName(TEXT("NativeSeed")),Read(Probe.First,0)));
        ASSERT_THAT(AreEqual(2,Append(Probe.First,TEXT("ScriptAppend"))));ASSERT_THAT(AreEqual(FName(TEXT("ScriptAppend")),Probe.First->Tags[1]));
        ASSERT_THAT(IsTrue(Write(Probe.First,0,TEXT("ScriptWrite"))));ASSERT_THAT(AreEqual(FName(TEXT("ScriptWrite")),Probe.First->Tags[0]));
        Probe.First->Tags[1]=TEXT("NativeWrite");ASSERT_THAT(AreEqual(FName(TEXT("NativeWrite")),Read(Probe.First,1)));
    }
    void ActorTagArraysRemainIndependentAcrossInstances()
    {
        FActorTagsProbe Probe;ASSERT_THAT(IsTrue(Prepare(Probe)));
        ASSERT_THAT(IsTrue(Probe.First->GetClass()==Probe.Second->GetClass()));
        ASSERT_THAT(AreEqual(1,Append(Probe.First,TEXT("FirstOnly"))));ASSERT_THAT(AreEqual(0,Probe.Second->Tags.Num()));ASSERT_THAT(AreEqual(0,Probe.Native->Tags.Num()));
        ASSERT_THAT(AreEqual(1,Append(Probe.Second,TEXT("SecondOnly"))));ASSERT_THAT(AreEqual(FName(TEXT("FirstOnly")),Read(Probe.First,0)));ASSERT_THAT(AreEqual(FName(TEXT("SecondOnly")),Read(Probe.Second,0)));
    }
    void SnapshotsAndCrossActorAssignmentsCopyArrayValues()
    {
        FActorTagsProbe Probe;ASSERT_THAT(IsTrue(Prepare(Probe)));Probe.Native->Tags.Add(TEXT("CopiedSeed"));
        UFunction* Copy=Probe.First->FindFunction(TEXT("CopyFrom"));ASSERT_THAT(IsNotNull(Copy));const auto* Source=FindFProperty<FObjectPropertyBase>(Copy,TEXT("Source"));ASSERT_THAT(IsNotNull(Source));
        FStructOnScope CopyParameters(Copy);Source->SetObjectPropertyValue_InContainer(CopyParameters.GetStructMemory(),Probe.Native);Probe.First->ProcessEvent(Copy,CopyParameters.GetStructMemory());
        ASSERT_THAT(AreEqual(1,Probe.First->Tags.Num()));ASSERT_THAT(AreEqual(FName(TEXT("CopiedSeed")),Read(Probe.First,0)));
        ASSERT_THAT(AreEqual(2,Append(Probe.First,TEXT("DestinationOnly"))));ASSERT_THAT(AreEqual(1,Probe.Native->Tags.Num()));
        UFunction* Snapshot=Probe.First->FindFunction(TEXT("Snapshot"));ASSERT_THAT(IsNotNull(Snapshot));const auto* Return=CastField<FArrayProperty>(Snapshot->GetReturnProperty());ASSERT_THAT(IsNotNull(Return));ASSERT_THAT(IsNotNull(CastField<FNameProperty>(Return->Inner)));
        FStructOnScope SnapshotParameters(Snapshot);Probe.First->ProcessEvent(Snapshot,SnapshotParameters.GetStructMemory());auto& Values=*Return->ContainerPtrToValuePtr<TArray<FName>>(SnapshotParameters.GetStructMemory());
        ASSERT_THAT(AreEqual(2,Values.Num()));Values[0]=TEXT("SnapshotOnly");ASSERT_THAT(AreEqual(FName(TEXT("CopiedSeed")),Probe.First->Tags[0]));
        Probe.First->Tags.Add(TEXT("AfterSnapshot"));ASSERT_THAT(AreEqual(2,Values.Num()));
    }
};

TEST_CASE("AngelscriptBind.Game.ActorTagsControls.ScriptAndNativeMutationsShareTheActorArray", "[Game][ActorTagsControls]")
{
	FBindFixture_RuntimeActorTagsControlTests_ActorTagsControls_0 FixtureInstance;
	FixtureInstance.ScriptAndNativeMutationsShareTheActorArray();
}
TEST_CASE("AngelscriptBind.Game.ActorTagsControls.ActorTagArraysRemainIndependentAcrossInstances", "[Game][ActorTagsControls]")
{
	FBindFixture_RuntimeActorTagsControlTests_ActorTagsControls_0 FixtureInstance;
	FixtureInstance.ActorTagArraysRemainIndependentAcrossInstances();
}
TEST_CASE("AngelscriptBind.Game.ActorTagsControls.SnapshotsAndCrossActorAssignmentsCopyArrayValues", "[Game][ActorTagsControls]")
{
	FBindFixture_RuntimeActorTagsControlTests_ActorTagsControls_0 FixtureInstance;
	FixtureInstance.SnapshotsAndCrossActorAssignmentsCopyArrayValues();
}

}
#endif
