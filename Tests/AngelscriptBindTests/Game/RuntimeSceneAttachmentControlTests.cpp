#include "as_scriptengine.h"
#include "as_definitions.h"
#include "as_scriptfunction.h"
#include "Misc/ScopeExit.h"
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
namespace AngelscriptSceneAttachmentControlTests
{
    struct FSceneAttachmentFixture
    {
        const FString Id=FGuid::NewGuid().ToString(EGuidFormats::Digits);
        const FString Root=FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("AgentTemp/ue-integration/restored-scene-attachment-controls")/Id);
        FAngelscriptRuntime Runtime;
        TStrongObjectPtr<UGameInstance> Instance;
        UWorld* World=nullptr;
        FString Error;
        bool Load(const FString& Source,const TCHAR* Filename)
        {
            if(!IFileManager::Get().MakeDirectory(*Root,true)||!FFileHelper::SaveStringToFile(Source,*(Root/Filename)))
            {Error=TEXT("Could not write old component source");return false;}
            FAngelscriptRuntimeStartupRequest Request{true,true};Request.SourceRoots.Add(Root);
            Request.ScriptPackageName=TEXT("/Script/ASSceneAttachmentControls_")+Id;
            Runtime.Start(Request);Error=Runtime.GetDiagnostic();return Runtime.IsReady();
        }
        bool CreateWorld()
        {
            if(World)return true;
            if(!GEngine){Error=TEXT("Missing engine");return false;}
            Instance.Reset(NewObject<UGameInstance>(GEngine));
            AngelscriptBindTests::InitializeHeadlessStandalone(Instance, FName(*(TEXT("ASSceneAttachmentControls_")+Id)),GetTransientPackage());
            World=Instance->GetWorld();if(!World){Error=TEXT("Missing initialized World");return false;}
            FURL URL;URL.AddOption(TEXT("game=/Script/Engine.GameModeBase"));
            if(!World->SetGameMode(URL)){Error=TEXT("Could not set component World GameMode");return false;}
            World->InitializeActorsForPlay(URL);return World->AreActorsInitialized();
        }
        AActor* Spawn(UClass* Class)
        {return Class&&CreateWorld()?World->SpawnActor<AActor>(Class,FTransform::Identity):nullptr;}
        void BeginPlay(){if(World&&!World->HasBegunPlay())World->BeginPlay();}
        ~FSceneAttachmentFixture()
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

    FString AttachmentControlSource()
    {
        return TEXT(R"AS(
UCLASS() class ASceneAttachmentControlActor:AActor
{
 UPROPERTY(DefaultComponent,RootComponent) USceneComponent Root;
 UPROPERTY(DefaultComponent,Attach=Root) USceneComponent Parent;
 UPROPERTY(DefaultComponent,Attach=Parent) USceneComponent Child;
 UPROPERTY() AActor OtherActor;
 UPROPERTY() USceneComponent OtherRoot;
 UFUNCTION() int QueryTree()
 {
  const USceneComponent ReadOnly=Child;
  USceneComponent NoComponent=nullptr; AActor NoActor=nullptr;
  return ReadOnly.IsAttachedTo(Root) && Child.IsAttachedTo(Parent)
   && !Root.IsAttachedTo(Child) && !Child.IsAttachedTo(OtherRoot)
   && Child.IsAttachedTo(this) && Root.IsAttachedTo(this)
   && !Child.IsAttachedTo(OtherActor)
   && !Child.IsAttachedTo(NoComponent) && !Child.IsAttachedTo(NoActor)?42:1;
 }
 UFUNCTION() int QueryCrossActor()
 {
  return OtherRoot.IsAttachedTo(Root) && OtherRoot.IsAttachedTo(this)
   && OtherRoot.IsAttachedTo(OtherActor) && !Child.IsAttachedTo(OtherActor)?42:1;
 }
 UFUNCTION() int QueryAfterReparent()
 {
  return Child.IsAttachedTo(OtherRoot) && !Child.IsAttachedTo(Root)
   && !Child.IsAttachedTo(Parent) && Child.IsAttachedTo(this)
   && Child.IsAttachedTo(OtherActor)?42:1;
 }
}
int MissingSceneReceiver(){USceneComponent Missing=nullptr;USceneComponent Parent=nullptr;return Missing.IsAttachedTo(Parent)?1:2;}
int RecoverySceneQuery(){return 42;}
)AS");
    }
    struct FAttachmentTree
    {
        FSceneAttachmentFixture Fixture;
        AActor* Actor=nullptr;
        AActor* Other=nullptr;
        USceneComponent* OtherRoot=nullptr;
    };
    asCScriptFunction* FindAttachmentGlobal(asCScriptEngine& Engine,const char* Name)
    {
        asCScriptFunction* Result=nullptr;
        for(const asCDefinitions* Graph:Engine.GetRegisteredDefinitions())
            for(asCScriptFunction* Function:Graph->GetFunctions())
                if(Function&&!Function->objectType&&Function->name==Name&&Engine.FindPublishedExecutable(Function->GetStableKey()))
                {if(Result&&Result!=Function)return nullptr;Result=Function;}
        return Result;
    }
struct FBindFixture_RuntimeSceneAttachmentControlTests_SceneAttachmentControls_0 : ::AngelscriptBindTest::FBindTestFixtureBase
{
	using SceneAttachmentControls = FBindFixture_RuntimeSceneAttachmentControlTests_SceneAttachmentControls_0;

    bool SetReference(AActor* Actor,const TCHAR* Name,UObject* Value)
    {
        const auto* Property=FindFProperty<FObjectPropertyBase>(Actor->GetClass(),Name);
        if(!TestRunner->TestNotNull(Name,Property))return false;
        Property->SetObjectPropertyValue_InContainer(Actor,Value);
        return TestRunner->TestTrue(Name,Property->GetObjectPropertyValue_InContainer(Actor)==Value);
    }
    USceneComponent* Component(AActor* Actor,const TCHAR* Name)
    {
        UObject* Value=nullptr;if(!ReadObjectByPath(*TestRunner,Actor,Name,Value,Name))return nullptr;
        return Cast<USceneComponent>(Value);
    }
    bool Prepare(FAttachmentTree& Tree)
    {
        if(!Tree.Fixture.Load(AttachmentControlSource(),TEXT("SceneAttachmentControl.as")))
        {TestRunner->AddError(Tree.Fixture.Error);return false;}
        UClass* Class=Tree.Fixture.Runtime.FindScriptClass(TEXT("ASceneAttachmentControlActor"));
        if(!TestRunner->TestNotNull(TEXT("Attachment control class"),Class))return false;
        Tree.Actor=Tree.Fixture.Spawn(Class);Tree.Other=Tree.Fixture.Spawn(AActor::StaticClass());
        if(!TestRunner->TestNotNull(TEXT("Attachment control actor"),Tree.Actor)||!TestRunner->TestNotNull(TEXT("Other native actor"),Tree.Other))return false;
        Tree.OtherRoot=NewObject<USceneComponent>(Tree.Other);
        if(!TestRunner->TestNotNull(TEXT("Other actor scene root"),Tree.OtherRoot))return false;
        Tree.Other->AddInstanceComponent(Tree.OtherRoot);Tree.Other->SetRootComponent(Tree.OtherRoot);Tree.OtherRoot->RegisterComponent();
        if(!SetReference(Tree.Actor,TEXT("OtherActor"),Tree.Other)||!SetReference(Tree.Actor,TEXT("OtherRoot"),Tree.OtherRoot))return false;
        Tree.Fixture.BeginPlay();
        return TestRunner->TestTrue(TEXT("Both real actors began play"),Tree.Actor->HasActorBegunPlay()&&Tree.Other->HasActorBegunPlay());
    }
    int32 Call(AActor* Actor,const TCHAR* Name)
    {
        UFunction* Function=Actor->FindFunction(Name);if(!TestRunner->TestNotNull(Name,Function))return INDEX_NONE;
        const auto* Return=CastField<FIntProperty>(Function->GetReturnProperty());if(!TestRunner->TestNotNull(TEXT("Integer control return"),Return))return INDEX_NONE;
        FStructOnScope Parameters(Function);Actor->ProcessEvent(Function,Parameters.GetStructMemory());
        return Return->GetPropertyValue_InContainer(Parameters.GetStructMemory());
    }
    void ComponentAndActorOverloadsRespectAttachmentGraph()
    {
        FAttachmentTree Tree;ASSERT_THAT(IsTrue(Prepare(Tree)));
        ASSERT_THAT(AreEqual(42,Call(Tree.Actor,TEXT("QueryTree"))));
    }
    void CrossActorAttachmentIncludesBothOwners()
    {
        FAttachmentTree Tree;ASSERT_THAT(IsTrue(Prepare(Tree)));
        USceneComponent* Root=Component(Tree.Actor,TEXT("Root"));ASSERT_THAT(IsNotNull(Root));
        ASSERT_THAT(IsTrue(Tree.OtherRoot->AttachToComponent(Root,FAttachmentTransformRules::KeepRelativeTransform)));
        ASSERT_THAT(AreEqual(42,Call(Tree.Actor,TEXT("QueryCrossActor"))));
    }
    void ReparentingUpdatesBothOverloadResults()
    {
        FAttachmentTree Tree;ASSERT_THAT(IsTrue(Prepare(Tree)));
        ASSERT_THAT(AreEqual(42,Call(Tree.Actor,TEXT("QueryTree"))));
        USceneComponent* Child=Component(Tree.Actor,TEXT("Child"));ASSERT_THAT(IsNotNull(Child));
        ASSERT_THAT(IsTrue(Child->AttachToComponent(Tree.OtherRoot,FAttachmentTransformRules::KeepRelativeTransform)));
        ASSERT_THAT(AreEqual(42,Call(Tree.Actor,TEXT("QueryAfterReparent"))));
    }
    void NullReceiverRaisesAndContextCanRetry()
    {
        FSceneAttachmentFixture Fixture;const bool Started=Fixture.Load(AttachmentControlSource(),TEXT("SceneAttachmentNullControl.as"));
        if(!Started)TestRunner->AddError(Fixture.Error);
        ASSERT_THAT(IsTrue(Started,*Fixture.Error));
        auto* Engine=static_cast<asCScriptEngine*>(Fixture.Runtime.GetScriptEngine());ASSERT_THAT(IsNotNull(Engine));
        auto* Bad=FindAttachmentGlobal(*Engine,"MissingSceneReceiver");auto* Good=FindAttachmentGlobal(*Engine,"RecoverySceneQuery");
        ASSERT_THAT(IsNotNull(Bad));ASSERT_THAT(IsNotNull(Good));
        asIScriptContext* Context=Engine->CreateContext();ASSERT_THAT(IsNotNull(Context));ON_SCOPE_EXIT{Context->Release();};
        ASSERT_THAT(AreEqual(0,Context->Prepare(Bad)));ASSERT_THAT(IsTrue(Context->Execute()==asEXECUTION_EXCEPTION));
        const FString Exception=Context->GetExceptionString()?UTF8_TO_TCHAR(Context->GetExceptionString()):TEXT("");
        ASSERT_THAT(IsTrue(Exception.Contains(TEXT("null"),ESearchCase::IgnoreCase),*Exception));
        ASSERT_THAT(AreEqual(0,Context->Prepare(Good)));ASSERT_THAT(IsTrue(Context->Execute()==asEXECUTION_FINISHED));
        ASSERT_THAT(AreEqual(42,static_cast<int32>(Context->GetReturnDWord())));ASSERT_THAT(IsTrue(Fixture.Runtime.IsReady()));
    }
};

TEST_CASE("AngelscriptBind.Game.SceneAttachmentControls.ComponentAndActorOverloadsRespectAttachmentGraph", "[Game][SceneAttachmentControls]")
{
	FBindFixture_RuntimeSceneAttachmentControlTests_SceneAttachmentControls_0 FixtureInstance;
	FixtureInstance.ComponentAndActorOverloadsRespectAttachmentGraph();
}
TEST_CASE("AngelscriptBind.Game.SceneAttachmentControls.CrossActorAttachmentIncludesBothOwners", "[Game][SceneAttachmentControls]")
{
	FBindFixture_RuntimeSceneAttachmentControlTests_SceneAttachmentControls_0 FixtureInstance;
	FixtureInstance.CrossActorAttachmentIncludesBothOwners();
}
TEST_CASE("AngelscriptBind.Game.SceneAttachmentControls.ReparentingUpdatesBothOverloadResults", "[Game][SceneAttachmentControls]")
{
	FBindFixture_RuntimeSceneAttachmentControlTests_SceneAttachmentControls_0 FixtureInstance;
	FixtureInstance.ReparentingUpdatesBothOverloadResults();
}
TEST_CASE("AngelscriptBind.Game.SceneAttachmentControls.NullReceiverRaisesAndContextCanRetry", "[Game][SceneAttachmentControls]")
{
	FBindFixture_RuntimeSceneAttachmentControlTests_SceneAttachmentControls_0 FixtureInstance;
	FixtureInstance.NullReceiverRaisesAndContextCanRetry();
}

}
#endif
