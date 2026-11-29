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
namespace AngelscriptComponentTickControlTests
{
    struct FComponentTickFixture
    {
        const FString Id=FGuid::NewGuid().ToString(EGuidFormats::Digits);
        const FString Root=FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("AgentTemp/ue-integration/component-tick-controls")/Id);
        FAngelscriptRuntime Runtime;
        TStrongObjectPtr<UGameInstance> Instance;
        UWorld* World=nullptr;
        FString Error;
        bool Load(const FString& Source,const TCHAR* Filename)
        {
            if(!IFileManager::Get().MakeDirectory(*Root,true)||!FFileHelper::SaveStringToFile(Source,*(Root/Filename)))
            {Error=TEXT("Could not write old component source");return false;}
            FAngelscriptRuntimeStartupRequest Request{true,true};Request.SourceRoots.Add(Root);
            Request.ScriptPackageName=TEXT("/Script/ASComponentTickControls_")+Id;
            Runtime.Start(Request);Error=Runtime.GetDiagnostic();return Runtime.IsReady();
        }
        bool CreateWorld()
        {
            if(World)return true;
            if(!GEngine){Error=TEXT("Missing engine");return false;}
            Instance.Reset(NewObject<UGameInstance>(GEngine));
            AngelscriptBindTests::InitializeHeadlessStandalone(Instance, FName(*(TEXT("ASComponentTickControls_")+Id)),GetTransientPackage());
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
        ~FComponentTickFixture()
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


    FString TickControlSource()
    {
        return TEXT(R"AS(
UCLASS() class UTickSchedulingProbe:UActorComponent
{
 UPROPERTY() int Count=0;
 UFUNCTION(BlueprintOverride) void Tick(float DeltaTime){Count++;}
}
UCLASS() class UTickBindingOperations:UObject
{
 UFUNCTION() bool Query(const UActorComponent Component){return Component.IsComponentTickEnabled();}
 UFUNCTION() void Enable(UActorComponent Component,bool Enabled){Component.SetComponentTickEnabled(Enabled);}
 UFUNCTION() void AddComponent(UActorComponent Component,UActorComponent Target){Component.AddTickPrerequisiteComponent(Target);}
 UFUNCTION() void RemoveComponent(UActorComponent Component,UActorComponent Target){Component.RemoveTickPrerequisiteComponent(Target);}
 UFUNCTION() void AddActor(UActorComponent Component,AActor Target){Component.AddTickPrerequisiteActor(Target);}
}
)AS");
    }
    struct FTickProbe
    {
        FComponentTickFixture Fixture;
        TStrongObjectPtr<UObject> Operations;
        AActor* Owner=nullptr;
        UActorComponent* Component=nullptr;
        UActorComponent* Other=nullptr;
        int32 Count()const
        {
            const auto* Property=FindFProperty<FIntProperty>(Component->GetClass(),TEXT("Count"));
            return Property?Property->GetPropertyValue_InContainer(Component):MIN_int32;
        }
    };
    bool HasPrerequisite(const UActorComponent& Component,const UObject* Object,const FTickFunction* Function)
    {
        for(const FTickPrerequisite& Entry:Component.PrimaryComponentTick.GetPrerequisites())
            if(Entry.PrerequisiteObject.Get()==Object&&Entry.Get()==Function)return true;
        return false;
    }
struct FBindFixture_RuntimeComponentTickControlTests_ComponentTickControls_0 : ::AngelscriptBindTest::FBindTestFixtureBase
{
	using ComponentTickControls = FBindFixture_RuntimeComponentTickControlTests_ComponentTickControls_0;

    bool Prepare(FTickProbe& Probe)
    {
        if(!Probe.Fixture.Load(TickControlSource(),TEXT("ComponentTickControl.as")))
        {TestRunner->AddError(Probe.Fixture.Error);return false;}
        UClass* ProbeClass=Probe.Fixture.Runtime.FindScriptClass(TEXT("UTickSchedulingProbe"));
        UClass* OperationsClass=Probe.Fixture.Runtime.FindScriptClass(TEXT("UTickBindingOperations"));
        if(!TestRunner->TestNotNull(TEXT("Tick probe class"),ProbeClass)||!TestRunner->TestNotNull(TEXT("Tick operations class"),OperationsClass))return false;
        Probe.Owner=Probe.Fixture.Spawn(AActor::StaticClass());if(!TestRunner->TestNotNull(TEXT("Native tick owner"),Probe.Owner))return false;
        Probe.Component=NewObject<UActorComponent>(Probe.Owner,ProbeClass);
        Probe.Other=NewObject<USceneComponent>(Probe.Owner);
        if(!TestRunner->TestNotNull(TEXT("Script tick component"),Probe.Component)||!TestRunner->TestNotNull(TEXT("Native prerequisite component"),Probe.Other))return false;
        Probe.Other->PrimaryComponentTick.bCanEverTick=true;
        Probe.Owner->AddInstanceComponent(Probe.Component);Probe.Component->RegisterComponent();
        Probe.Owner->AddInstanceComponent(Probe.Other);Probe.Other->RegisterComponent();
        Probe.Operations.Reset(NewObject<UObject>(GetTransientPackage(),OperationsClass));
        return TestRunner->TestTrue(TEXT("Native components registered"),Probe.Component->IsRegistered()&&Probe.Other->IsRegistered())
            &&TestRunner->TestNotNull(TEXT("Native script tick count property"),FindFProperty<FIntProperty>(ProbeClass,TEXT("Count")))
            &&TestRunner->TestTrue(TEXT("Operations object created"),Probe.Operations.IsValid());
    }
    bool Call(FTickProbe& Probe,const TCHAR* Name,UObject* Target=nullptr,bool Enabled=false)
    {
        UFunction* Function=Probe.Operations->FindFunction(Name);if(!TestRunner->TestNotNull(Name,Function))return false;
        const auto* Component=FindFProperty<FObjectPropertyBase>(Function,TEXT("Component"));
        if(!TestRunner->TestNotNull(TEXT("Native component parameter"),Component))return false;
        FStructOnScope Parameters(Function);uint8* Memory=Parameters.GetStructMemory();
        Component->SetObjectPropertyValue_InContainer(Memory,Probe.Component);
        if(const auto* TargetProperty=FindFProperty<FObjectPropertyBase>(Function,TEXT("Target")))TargetProperty->SetObjectPropertyValue_InContainer(Memory,Target);
        if(const auto* Flag=FindFProperty<FBoolProperty>(Function,TEXT("Enabled")))Flag->SetPropertyValue_InContainer(Memory,Enabled);
        Probe.Operations->ProcessEvent(Function,Memory);
        if(const auto* Return=CastField<FBoolProperty>(Function->GetReturnProperty()))return Return->GetPropertyValue_InContainer(Memory);
        return true;
    }
    void TickSwitchAndConstQueryControlRealWorldScheduling()
    {
        FTickProbe Probe;ASSERT_THAT(IsTrue(Prepare(Probe)));Probe.Fixture.BeginPlay();
        ASSERT_THAT(IsTrue(Probe.Component->PrimaryComponentTick.bCanEverTick));
        ASSERT_THAT(AreEqual(Probe.Component->IsComponentTickEnabled(),Call(Probe,TEXT("Query"))));
        const int32 Before=Probe.Count();Probe.Fixture.TickWorld(0.02f,1);ASSERT_THAT(IsTrue(Probe.Count()>Before));
        ASSERT_THAT(IsTrue(Call(Probe,TEXT("Enable"),nullptr,false)));ASSERT_THAT(IsFalse(Call(Probe,TEXT("Query"))));
        ASSERT_THAT(IsFalse(Probe.Component->IsComponentTickEnabled()));
        const int32 Disabled=Probe.Count();Probe.Fixture.TickWorld(0.02f,2);ASSERT_THAT(AreEqual(Disabled,Probe.Count()));
        ASSERT_THAT(IsTrue(Call(Probe,TEXT("Enable"),nullptr,true)));ASSERT_THAT(IsTrue(Call(Probe,TEXT("Query"))));
        Probe.Fixture.TickWorld(0.02f,1);ASSERT_THAT(IsTrue(Probe.Count()>Disabled));
        ASSERT_THAT(IsTrue(Call(Probe,TEXT("Enable"),nullptr,false)));Probe.Component->PrimaryComponentTick.bCanEverTick=false;
        ASSERT_THAT(IsTrue(Call(Probe,TEXT("Enable"),nullptr,true)));ASSERT_THAT(IsFalse(Call(Probe,TEXT("Query"))));
        const int32 CannotTick=Probe.Count();Probe.Fixture.TickWorld(0.02f,1);ASSERT_THAT(AreEqual(CannotTick,Probe.Count()));
    }
    void ComponentPrerequisitesUseNativeTickFunctionDeduplicateAndRemove()
    {
        FTickProbe Probe;ASSERT_THAT(IsTrue(Prepare(Probe)));
        const int32 Before=Probe.Component->PrimaryComponentTick.GetPrerequisites().Num();
        ASSERT_THAT(IsTrue(Call(Probe,TEXT("AddComponent"),Probe.Other)));
        ASSERT_THAT(IsTrue(HasPrerequisite(*Probe.Component,Probe.Other,&Probe.Other->PrimaryComponentTick)));
        ASSERT_THAT(AreEqual(Before+1,Probe.Component->PrimaryComponentTick.GetPrerequisites().Num()));
        ASSERT_THAT(IsTrue(Call(Probe,TEXT("AddComponent"),Probe.Other)));
        ASSERT_THAT(AreEqual(Before+1,Probe.Component->PrimaryComponentTick.GetPrerequisites().Num()));
        ASSERT_THAT(IsTrue(Call(Probe,TEXT("RemoveComponent"),Probe.Other)));
        ASSERT_THAT(IsFalse(HasPrerequisite(*Probe.Component,Probe.Other,&Probe.Other->PrimaryComponentTick)));
        ASSERT_THAT(AreEqual(Before,Probe.Component->PrimaryComponentTick.GetPrerequisites().Num()));
        ASSERT_THAT(IsTrue(Call(Probe,TEXT("RemoveComponent"),Probe.Other)));
        ASSERT_THAT(AreEqual(Before,Probe.Component->PrimaryComponentTick.GetPrerequisites().Num()));
    }
    void ActorPrerequisiteUsesTheActorsNativeTickFunction()
    {
        FTickProbe Probe;ASSERT_THAT(IsTrue(Prepare(Probe)));Probe.Owner->PrimaryActorTick.bCanEverTick=true;
        const int32 Before=Probe.Component->PrimaryComponentTick.GetPrerequisites().Num();
        ASSERT_THAT(IsTrue(Call(Probe,TEXT("AddActor"),Probe.Owner)));
        ASSERT_THAT(IsTrue(HasPrerequisite(*Probe.Component,Probe.Owner,&Probe.Owner->PrimaryActorTick)));
        ASSERT_THAT(AreEqual(Before+1,Probe.Component->PrimaryComponentTick.GetPrerequisites().Num()));
        ASSERT_THAT(IsTrue(Call(Probe,TEXT("AddActor"),Probe.Owner)));
        ASSERT_THAT(AreEqual(Before+1,Probe.Component->PrimaryComponentTick.GetPrerequisites().Num()));
        Probe.Component->RemoveTickPrerequisiteActor(Probe.Owner);
        ASSERT_THAT(AreEqual(Before,Probe.Component->PrimaryComponentTick.GetPrerequisites().Num()));
    }
    void NullAndUntickablePrerequisitesPreserveNativeNoOpRules()
    {
        FTickProbe Probe;ASSERT_THAT(IsTrue(Prepare(Probe)));
        const int32 Before=Probe.Component->PrimaryComponentTick.GetPrerequisites().Num();
        ASSERT_THAT(IsTrue(Call(Probe,TEXT("AddComponent"))));ASSERT_THAT(IsTrue(Call(Probe,TEXT("RemoveComponent"))));
        ASSERT_THAT(IsTrue(Call(Probe,TEXT("AddActor"))));
        ASSERT_THAT(AreEqual(Before,Probe.Component->PrimaryComponentTick.GetPrerequisites().Num()));
        Probe.Other->PrimaryComponentTick.bCanEverTick=false;Probe.Owner->PrimaryActorTick.bCanEverTick=false;
        ASSERT_THAT(IsTrue(Call(Probe,TEXT("AddComponent"),Probe.Other)));ASSERT_THAT(IsTrue(Call(Probe,TEXT("AddActor"),Probe.Owner)));
        ASSERT_THAT(AreEqual(Before,Probe.Component->PrimaryComponentTick.GetPrerequisites().Num()));
        Probe.Component->PrimaryComponentTick.bCanEverTick=false;Probe.Other->PrimaryComponentTick.bCanEverTick=true;Probe.Owner->PrimaryActorTick.bCanEverTick=true;
        ASSERT_THAT(IsTrue(Call(Probe,TEXT("AddComponent"),Probe.Other)));ASSERT_THAT(IsTrue(Call(Probe,TEXT("AddActor"),Probe.Owner)));
        ASSERT_THAT(AreEqual(Before,Probe.Component->PrimaryComponentTick.GetPrerequisites().Num()));
    }
};

TEST_CASE("AngelscriptBind.Game.ComponentTickControls.TickSwitchAndConstQueryControlRealWorldScheduling", "[Game][ComponentTickControls]")
{
	FBindFixture_RuntimeComponentTickControlTests_ComponentTickControls_0 FixtureInstance;
	FixtureInstance.TickSwitchAndConstQueryControlRealWorldScheduling();
}
TEST_CASE("AngelscriptBind.Game.ComponentTickControls.ComponentPrerequisitesUseNativeTickFunctionDeduplicateAndRemove", "[Game][ComponentTickControls]")
{
	FBindFixture_RuntimeComponentTickControlTests_ComponentTickControls_0 FixtureInstance;
	FixtureInstance.ComponentPrerequisitesUseNativeTickFunctionDeduplicateAndRemove();
}
TEST_CASE("AngelscriptBind.Game.ComponentTickControls.ActorPrerequisiteUsesTheActorsNativeTickFunction", "[Game][ComponentTickControls]")
{
	FBindFixture_RuntimeComponentTickControlTests_ComponentTickControls_0 FixtureInstance;
	FixtureInstance.ActorPrerequisiteUsesTheActorsNativeTickFunction();
}
TEST_CASE("AngelscriptBind.Game.ComponentTickControls.NullAndUntickablePrerequisitesPreserveNativeNoOpRules", "[Game][ComponentTickControls]")
{
	FBindFixture_RuntimeComponentTickControlTests_ComponentTickControls_0 FixtureInstance;
	FixtureInstance.NullAndUntickablePrerequisitesPreserveNativeNoOpRules();
}

}
#endif
