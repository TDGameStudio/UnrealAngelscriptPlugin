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
namespace AngelscriptComponentOperationControlTests
{
    struct FOperationControlFixture
    {
        const FString Id=FGuid::NewGuid().ToString(EGuidFormats::Digits);
        const FString Root=FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("AgentTemp/ue-integration/component-operation-controls")/Id);
        FAngelscriptRuntime Runtime;
        TStrongObjectPtr<UGameInstance> Instance;
        UWorld* World=nullptr;
        FString Error;
        bool Load(const FString& Source,const TCHAR* Filename)
        {
            if(!IFileManager::Get().MakeDirectory(*Root,true)||!FFileHelper::SaveStringToFile(Source,*(Root/Filename)))
            {Error=TEXT("Could not write old component source");return false;}
            FAngelscriptRuntimeStartupRequest Request{true,true};Request.SourceRoots.Add(Root);
            Request.ScriptPackageName=TEXT("/Script/ASComponentOperationControls_")+Id;
            Runtime.Start(Request);Error=Runtime.GetDiagnostic();return Runtime.IsReady();
        }
        bool CreateWorld()
        {
            if(World)return true;
            if(!GEngine){Error=TEXT("Missing engine");return false;}
            Instance.Reset(NewObject<UGameInstance>(GEngine));
            AngelscriptBindTests::InitializeHeadlessStandalone(Instance, FName(*(TEXT("ASComponentOperationControls_")+Id)),GetTransientPackage());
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
        ~FOperationControlFixture()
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
    struct FOperationControlWorld
    {
        FOperationControlFixture& Fixture;
        explicit FOperationControlWorld(FOperationControlFixture& In):Fixture(In){}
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

    FString OperationSource()
    {
        return TEXT(R"AS(
UCLASS() class UOperationProbe:USceneComponent
{
 UPROPERTY() int Count=0;
 UFUNCTION(BlueprintOverride) void Tick(float DeltaTime){Count++;}
}
UCLASS() class UOperationDerived:UOperationProbe{}
UCLASS() class UComponentOperationAPI:UObject
{
 UFUNCTION() bool Active(const UActorComponent Component){return Component.IsActive();}
 UFUNCTION() void Activate(UActorComponent Component){Component.Activate(true);}
 UFUNCTION() void Deactivate(UActorComponent Component){Component.Deactivate();}
 UFUNCTION() void Tag(UActorComponent Component,FName Value){Component.ComponentTags.Add(Value);}
 UFUNCTION() bool Has(const UActorComponent Component,FName Value){return Component.ComponentHasTag(Value);}
 UFUNCTION() TArray<FName> Snapshot(UActorComponent Component){return Component.ComponentTags;}
 UFUNCTION() void CopyFrom(UActorComponent Component,UActorComponent Source){Component.ComponentTags=Source.ComponentTags;}
 UFUNCTION() UActorComponent One(const AActor Actor,UClass Class){return Actor.GetComponentByClass(Class);}
 UFUNCTION() TArray<UActorComponent> Tagged(const AActor Actor,UClass Class,FName Value){return Actor.GetComponentsByTag(Class,Value);}
 UFUNCTION() float32 Interval(const UActorComponent Component){return Component.GetComponentTickInterval();}
 UFUNCTION() void SetInterval(UActorComponent Component,float32 Seconds){Component.SetComponentTickInterval(Seconds);}
}
)AS");
    }
    struct FOperationProbe
    {
        FOperationControlFixture Fixture;TStrongObjectPtr<UObject> API;
        AActor* Owner=nullptr;AActor* OtherOwner=nullptr;AActor* QueryActor=nullptr;
        UActorComponent* Component=nullptr;UActorComponent* Derived=nullptr;UActorComponent* Foreign=nullptr;
        UClass* BaseClass=nullptr;UClass* DerivedClass=nullptr;UClass* QueryClass=nullptr;
        int32 Count()const
        {const auto* Property=FindFProperty<FIntProperty>(Component->GetClass(),TEXT("Count"));return Property?Property->GetPropertyValue_InContainer(Component):MIN_int32;}
    };
    struct FOperationResult
    {bool Flag=false;float Seconds=-1.0f;UObject* Object=nullptr;TArray<FName> Names;TArray<UActorComponent*> Components;};
struct FBindFixture_RuntimeComponentOperationControlTests_ComponentOperationControls_0 : ::AngelscriptBindTest::FBindTestFixtureBase
{
	using ComponentOperationControls = FBindFixture_RuntimeComponentOperationControlTests_ComponentOperationControls_0;

    bool Prepare(FOperationProbe& Probe)
    {
        if(!Probe.Fixture.Load(OperationSource(),TEXT("ComponentOperationControl.as")))
        {TestRunner->AddError(Probe.Fixture.Error);return false;}
        Probe.BaseClass=Probe.Fixture.Runtime.FindScriptClass(TEXT("UOperationProbe"));Probe.DerivedClass=Probe.Fixture.Runtime.FindScriptClass(TEXT("UOperationDerived"));
        UClass* APIClass=Probe.Fixture.Runtime.FindScriptClass(TEXT("UComponentOperationAPI"));
        if(!TestRunner->TestNotNull(TEXT("Component base class"),Probe.BaseClass)||!TestRunner->TestNotNull(TEXT("Component derived class"),Probe.DerivedClass)||!TestRunner->TestNotNull(TEXT("Operation API class"),APIClass))return false;
        Probe.Owner=Probe.Fixture.Spawn(AActor::StaticClass());Probe.OtherOwner=Probe.Fixture.Spawn(AActor::StaticClass());
        if(!TestRunner->TestNotNull(TEXT("Operation owner"),Probe.Owner)||!TestRunner->TestNotNull(TEXT("Other owner"),Probe.OtherOwner))return false;
        Probe.Component=NewObject<UActorComponent>(Probe.Owner,Probe.BaseClass);Probe.Derived=NewObject<UActorComponent>(Probe.Owner,Probe.DerivedClass);Probe.Foreign=NewObject<UActorComponent>(Probe.OtherOwner,Probe.DerivedClass);
        if(!TestRunner->TestNotNull(TEXT("Concrete script component"),Probe.Component)||!TestRunner->TestNotNull(TEXT("Derived component"),Probe.Derived)||!TestRunner->TestNotNull(TEXT("Foreign component"),Probe.Foreign))return false;
        Probe.Owner->AddInstanceComponent(Probe.Component);Probe.Component->RegisterComponent();Probe.Owner->AddInstanceComponent(Probe.Derived);Probe.Derived->RegisterComponent();Probe.OtherOwner->AddInstanceComponent(Probe.Foreign);Probe.Foreign->RegisterComponent();
        Probe.QueryActor=Probe.Owner;Probe.QueryClass=Probe.BaseClass;Probe.API.Reset(NewObject<UObject>(GetTransientPackage(),APIClass));
        return TestRunner->TestTrue(TEXT("Operation API and native registrations"),Probe.API.IsValid()&&Probe.Component->IsRegistered()&&Probe.Derived->IsRegistered()&&Probe.Foreign->IsRegistered());
    }
    bool Call(FOperationProbe& Probe,const TCHAR* Name,FOperationResult& Result,UActorComponent* Component=nullptr,UActorComponent* Source=nullptr,FName Value=NAME_None,float Seconds=0.0f)
    {
        UFunction* Function=Probe.API->FindFunction(Name);if(!TestRunner->TestNotNull(Name,Function))return false;
        FStructOnScope Parameters(Function);uint8* Memory=Parameters.GetStructMemory();
        const auto SetObject=[&](const TCHAR* Parameter,UObject* Object){if(const auto* Property=FindFProperty<FObjectPropertyBase>(Function,Parameter))Property->SetObjectPropertyValue_InContainer(Memory,Object);};
        SetObject(TEXT("Component"),Component?Component:Probe.Component);SetObject(TEXT("Source"),Source);SetObject(TEXT("Actor"),Probe.QueryActor);SetObject(TEXT("Class"),Probe.QueryClass);
        if(const auto* Property=FindFProperty<FNameProperty>(Function,TEXT("Value")))Property->SetPropertyValue_InContainer(Memory,Value);
        if(const auto* Property=FindFProperty<FFloatProperty>(Function,TEXT("Seconds")))Property->SetPropertyValue_InContainer(Memory,Seconds);
        Probe.API->ProcessEvent(Function,Memory);Result=FOperationResult{};
        if(const auto* BoolReturn=CastField<FBoolProperty>(Function->GetReturnProperty()))Result.Flag=BoolReturn->GetPropertyValue_InContainer(Memory);
        else if(const auto* FloatReturn=CastField<FFloatProperty>(Function->GetReturnProperty()))Result.Seconds=FloatReturn->GetPropertyValue_InContainer(Memory);
        else if(const auto* ObjectReturn=CastField<FObjectPropertyBase>(Function->GetReturnProperty()))Result.Object=ObjectReturn->GetObjectPropertyValue_InContainer(Memory);
        else if(const auto* ArrayReturn=CastField<FArrayProperty>(Function->GetReturnProperty()))
        {
            if(CastField<FNameProperty>(ArrayReturn->Inner))Result.Names=*ArrayReturn->ContainerPtrToValuePtr<TArray<FName>>(Memory);
            else if(CastField<FObjectPropertyBase>(ArrayReturn->Inner))Result.Components=*ArrayReturn->ContainerPtrToValuePtr<TArray<UActorComponent*>>(Memory);
            else return TestRunner->TestTrue(TEXT("Known native array result"),false);
        }
        return true;
    }
    void ActivationQueryMatchesNativeStateAndTickEnable()
    {
        FOperationProbe Probe;ASSERT_THAT(IsTrue(Prepare(Probe)));Probe.Fixture.BeginPlay();FOperationResult Result;
        ASSERT_THAT(IsTrue(Call(Probe,TEXT("Active"),Result)));ASSERT_THAT(AreEqual(Probe.Component->IsActive(),Result.Flag));
        ASSERT_THAT(IsTrue(Call(Probe,TEXT("Activate"),Result)));ASSERT_THAT(IsTrue(Probe.Component->IsActive()));ASSERT_THAT(IsTrue(Probe.Component->IsComponentTickEnabled()));
        ASSERT_THAT(IsTrue(Call(Probe,TEXT("Active"),Result)));ASSERT_THAT(IsTrue(Result.Flag));
        ASSERT_THAT(IsTrue(Call(Probe,TEXT("Deactivate"),Result)));ASSERT_THAT(IsFalse(Probe.Component->IsActive()));ASSERT_THAT(IsFalse(Probe.Component->IsComponentTickEnabled()));
        ASSERT_THAT(IsTrue(Call(Probe,TEXT("Active"),Result)));ASSERT_THAT(IsFalse(Result.Flag));
        ASSERT_THAT(IsTrue(Call(Probe,TEXT("Activate"),Result)));ASSERT_THAT(IsTrue(Probe.Component->IsActive()));ASSERT_THAT(IsFalse(Probe.Derived->IsActive()));
    }
    void ComponentTagsShareNativeStorageAndCopyWithoutAliasing()
    {
        FOperationProbe Probe;ASSERT_THAT(IsTrue(Prepare(Probe)));FOperationResult Result;
        Probe.Component->ComponentTags.Add(TEXT("NativeSeed"));ASSERT_THAT(IsTrue(Call(Probe,TEXT("Has"),Result,nullptr,nullptr,TEXT("nativeseed"))));ASSERT_THAT(IsTrue(Result.Flag));
        ASSERT_THAT(IsTrue(Call(Probe,TEXT("Tag"),Result,nullptr,nullptr,TEXT("ScriptTag"))));ASSERT_THAT(AreEqual(2,Probe.Component->ComponentTags.Num()));ASSERT_THAT(IsTrue(Probe.Component->ComponentTags.Contains(TEXT("ScriptTag"))));
        ASSERT_THAT(AreEqual(0,Probe.Derived->ComponentTags.Num()));ASSERT_THAT(AreEqual(0,Probe.Foreign->ComponentTags.Num()));
        ASSERT_THAT(IsTrue(Call(Probe,TEXT("Snapshot"),Result)));ASSERT_THAT(AreEqual(2,Result.Names.Num()));Result.Names[0]=TEXT("SnapshotOnly");ASSERT_THAT(AreEqual(FName(TEXT("NativeSeed")),Probe.Component->ComponentTags[0]));
        ASSERT_THAT(IsTrue(Call(Probe,TEXT("CopyFrom"),Result,Probe.Derived,Probe.Component)));ASSERT_THAT(AreEqual(2,Probe.Derived->ComponentTags.Num()));
        ASSERT_THAT(IsTrue(Call(Probe,TEXT("Tag"),Result,Probe.Derived,nullptr,TEXT("DerivedOnly"))));ASSERT_THAT(AreEqual(2,Probe.Component->ComponentTags.Num()));ASSERT_THAT(AreEqual(3,Probe.Derived->ComponentTags.Num()));
    }
    void ClassAndTagQueriesReturnExactOwnedComponentIdentities()
    {
        FOperationProbe Probe;ASSERT_THAT(IsTrue(Prepare(Probe)));FOperationResult Result;
        for(UActorComponent* Component:{Probe.Component,Probe.Derived,Probe.Foreign})Component->ComponentTags.Add(TEXT("SharedTag"));
        ASSERT_THAT(IsTrue(Call(Probe,TEXT("One"),Result)));ASSERT_THAT(IsTrue(Result.Object==Probe.Owner->GetComponentByClass(Probe.BaseClass)));ASSERT_THAT(IsTrue(Result.Object==Probe.Component||Result.Object==Probe.Derived));
        ASSERT_THAT(IsTrue(Call(Probe,TEXT("Tagged"),Result,nullptr,nullptr,TEXT("SharedTag"))));ASSERT_THAT(AreEqual(2,Result.Components.Num()));ASSERT_THAT(IsTrue(Result.Components.Contains(Probe.Component)));ASSERT_THAT(IsTrue(Result.Components.Contains(Probe.Derived)));ASSERT_THAT(IsFalse(Result.Components.Contains(Probe.Foreign)));
        Probe.QueryClass=Probe.DerivedClass;ASSERT_THAT(IsTrue(Call(Probe,TEXT("One"),Result)));ASSERT_THAT(IsTrue(Result.Object==Probe.Derived));
        ASSERT_THAT(IsTrue(Call(Probe,TEXT("Tagged"),Result,nullptr,nullptr,TEXT("SharedTag"))));ASSERT_THAT(AreEqual(1,Result.Components.Num()));ASSERT_THAT(IsTrue(Result.Components[0]==Probe.Derived));
        Probe.QueryActor=Probe.OtherOwner;ASSERT_THAT(IsTrue(Call(Probe,TEXT("Tagged"),Result,nullptr,nullptr,TEXT("SharedTag"))));ASSERT_THAT(AreEqual(1,Result.Components.Num()));ASSERT_THAT(IsTrue(Result.Components[0]==Probe.Foreign));
    }
    void NullClassMissingClassAndMissingTagReturnEmptyWithoutMutation()
    {
        FOperationProbe Probe;ASSERT_THAT(IsTrue(Prepare(Probe)));FOperationResult Result;const int32 Before=Probe.Owner->GetComponents().Num();
        Probe.QueryClass=nullptr;ASSERT_THAT(IsTrue(Call(Probe,TEXT("One"),Result)));ASSERT_THAT(IsNull(Result.Object));ASSERT_THAT(IsTrue(Call(Probe,TEXT("Tagged"),Result,nullptr,nullptr,TEXT("Missing"))));ASSERT_THAT(AreEqual(0,Result.Components.Num()));
        Probe.QueryClass=UAudioComponent::StaticClass();ASSERT_THAT(IsTrue(Call(Probe,TEXT("One"),Result)));ASSERT_THAT(IsNull(Result.Object));ASSERT_THAT(IsTrue(Call(Probe,TEXT("Tagged"),Result,nullptr,nullptr,TEXT("Missing"))));ASSERT_THAT(AreEqual(0,Result.Components.Num()));
        Probe.QueryClass=Probe.BaseClass;ASSERT_THAT(IsTrue(Call(Probe,TEXT("Tagged"),Result,nullptr,nullptr,TEXT("Missing"))));ASSERT_THAT(AreEqual(0,Result.Components.Num()));ASSERT_THAT(AreEqual(Before,Probe.Owner->GetComponents().Num()));
    }
    void TickIntervalRoundTripsAndLimitsRealWorldTicks()
    {
        FOperationProbe Probe;ASSERT_THAT(IsTrue(Prepare(Probe)));Probe.Fixture.BeginPlay();FOperationResult Result;
        for(float Seconds:{0.125f,0.25f,0.05f}){ASSERT_THAT(IsTrue(Call(Probe,TEXT("SetInterval"),Result,nullptr,nullptr,NAME_None,Seconds)));ASSERT_THAT(IsTrue(Probe.Component->PrimaryComponentTick.TickInterval==Seconds));ASSERT_THAT(IsTrue(Call(Probe,TEXT("Interval"),Result)));ASSERT_THAT(IsTrue(Result.Seconds==Seconds));}
        ASSERT_THAT(IsTrue(Call(Probe,TEXT("SetInterval"),Result,nullptr,nullptr,NAME_None,0.1f)));Probe.Component->SetComponentTickEnabled(true);
        const int32 Before=Probe.Count();Probe.Fixture.TickWorld(0.02f,20);const int32 Ticks=Probe.Count()-Before;ASSERT_THAT(IsTrue(Ticks>0));ASSERT_THAT(IsTrue(Ticks<20));
        Probe.Component->SetComponentTickEnabled(false);const int32 Disabled=Probe.Count();Probe.Fixture.TickWorld(0.02f,10);ASSERT_THAT(AreEqual(Disabled,Probe.Count()));
    }
};

TEST_CASE("AngelscriptBind.Game.ComponentOperationControls.ActivationQueryMatchesNativeStateAndTickEnable", "[Game][ComponentOperationControls]")
{
	FBindFixture_RuntimeComponentOperationControlTests_ComponentOperationControls_0 FixtureInstance;
	FixtureInstance.ActivationQueryMatchesNativeStateAndTickEnable();
}
TEST_CASE("AngelscriptBind.Game.ComponentOperationControls.ComponentTagsShareNativeStorageAndCopyWithoutAliasing", "[Game][ComponentOperationControls]")
{
	FBindFixture_RuntimeComponentOperationControlTests_ComponentOperationControls_0 FixtureInstance;
	FixtureInstance.ComponentTagsShareNativeStorageAndCopyWithoutAliasing();
}
TEST_CASE("AngelscriptBind.Game.ComponentOperationControls.ClassAndTagQueriesReturnExactOwnedComponentIdentities", "[Game][ComponentOperationControls]")
{
	FBindFixture_RuntimeComponentOperationControlTests_ComponentOperationControls_0 FixtureInstance;
	FixtureInstance.ClassAndTagQueriesReturnExactOwnedComponentIdentities();
}
TEST_CASE("AngelscriptBind.Game.ComponentOperationControls.NullClassMissingClassAndMissingTagReturnEmptyWithoutMutation", "[Game][ComponentOperationControls]")
{
	FBindFixture_RuntimeComponentOperationControlTests_ComponentOperationControls_0 FixtureInstance;
	FixtureInstance.NullClassMissingClassAndMissingTagReturnEmptyWithoutMutation();
}
TEST_CASE("AngelscriptBind.Game.ComponentOperationControls.TickIntervalRoundTripsAndLimitsRealWorldTicks", "[Game][ComponentOperationControls]")
{
	FBindFixture_RuntimeComponentOperationControlTests_ComponentOperationControls_0 FixtureInstance;
	FixtureInstance.TickIntervalRoundTripsAndLimitsRealWorldTicks();
}

}
#endif
