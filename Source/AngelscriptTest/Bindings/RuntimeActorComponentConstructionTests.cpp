#include "CQTest.h"
#include "Runtime/AngelscriptRuntime.h"
#include "Core/AngelscriptEngine.h"
#include "ClassGenerator/ASClass.h"
#include "ClassGenerator/ASFunction.h"
#include "Components/ActorComponent.h"
#include "Engine/Blueprint.h"
#include "Engine/BlueprintGeneratedClass.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "Kismet2/KismetEditorUtilities.h"
#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Guid.h"
#include "Misc/Paths.h"
#include "RuntimeNetworkWorldTestUtils.h"
#include "UObject/Package.h"
#include "UObject/StrongObjectPtr.h"
#include "UObject/UnrealType.h"

#if WITH_EDITOR && WITH_ANGELSCRIPT_TESTS && WITH_DEV_AUTOMATION_TESTS
namespace AngelscriptRuntimeConstructionOrderTests
{
    struct FRuntimeOwner
    {
        FString Id=FGuid::NewGuid().ToString(EGuidFormats::Digits);
        FString Root=FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("AgentTemp/ue-integration/actor-component-construction")/Id);
        FAngelscriptRuntime Runtime;
        bool Write(const FString& Source){return IFileManager::Get().MakeDirectory(*Root,true)&&FFileHelper::SaveStringToFile(Source,*(Root/TEXT("Construction.as")));}
        FAngelscriptRuntimeStartupRequest Request()const
        {
            FAngelscriptRuntimeStartupRequest R{true,true};R.SourceRoots.Add(Root);R.ScriptPackageName=TEXT("/Script/ASUnifiedConstruction_")+Id;return R;
        }
        bool Start(FAutomationTestBase& Test,const FString& Source)
        {
            if(!Test.TestTrue(TEXT("Write actual construction source"),Write(Source)))return false;
            Runtime.Start(Request());return Test.TestTrue(*Runtime.GetDiagnostic(),Runtime.IsReady());
        }
    };
    struct FWorldOwner
    {
        AngelscriptNetworkTestUtils::FScopedInactiveWorldCleanup InactiveWorldCleanup;
        TStrongObjectPtr<UGameInstance> Instance;
        UWorld* World=nullptr;
        bool Create()
        {
            if(!GEngine)return false;
            InactiveWorldCleanup.Begin();
            Instance.Reset(NewObject<UGameInstance>(GEngine));
            Instance->InitializeStandalone(FName(*(TEXT("ASConstructionWorld_")+FGuid::NewGuid().ToString(EGuidFormats::Digits))),GetTransientPackage());
            World=Instance->GetWorld();if(!World)return false;
            FURL Url;Url.AddOption(TEXT("game=/Script/Engine.GameModeBase"));
            if(!World->SetGameMode(Url))return false;
            World->InitializeActorsForPlay(Url);return World->AreActorsInitialized();
        }
        ~FWorldOwner()
        {
            if(World){if(World->HasBegunPlay())World->EndPlay(EEndPlayReason::Quit);if(!World->bIsTearingDown)World->BeginTearingDown();if(Instance)Instance->Shutdown();GEngine->ShutdownWorldNetDriver(World);World->DestroyWorld(false);GEngine->DestroyWorldContext(World);World=nullptr;}
            Instance.Reset();InactiveWorldCleanup.Cleanup();
        }
    };
    static const TCHAR* ActorSource=TEXT(R"AS(
UCLASS()
class AUnifiedConstructionParent : AActor
{
    UPROPERTY() int Trace = 1;
    UPROPERTY() int ParentValue = 17;
    AUnifiedConstructionParent() { Trace = Trace * 10 + 2; ParentValue += 5; }
    default Trace = Trace * 10 + 3;
    default NetPriority = 3.5f;
}
UCLASS()
class AUnifiedConstructionChild : AUnifiedConstructionParent
{
    UPROPERTY() int ChildValue = 29;
    AUnifiedConstructionChild() { Trace = Trace * 10 + 4; ChildValue += 7; }
    default Trace = Trace * 10 + 5;
    default NetPriority = 4.5f;
    default SetReplicates(true);
    default SetReplicateMovement(true);
    UFUNCTION() int ReadTrace() { return Trace; }
}
)AS");
    static const TCHAR* ComponentSource=TEXT(R"AS(
UCLASS()
class UUnifiedConstructionParent : UActorComponent
{
    UPROPERTY() int Trace = 1;
    UPROPERTY() int ParentValue = 17;
    UUnifiedConstructionParent() { Trace = Trace * 10 + 2; ParentValue += 5; }
    default Trace = Trace * 10 + 3;
    default ComponentTags.Add(FName("ParentDefault"));
}
UCLASS()
class UUnifiedConstructionChild : UUnifiedConstructionParent
{
    UPROPERTY() int ChildValue = 29;
    UUnifiedConstructionChild() { Trace = Trace * 10 + 4; ChildValue += 7; }
    default Trace = Trace * 10 + 5;
    default ComponentTags.Add(FName("ChildDefault"));
    default SetAutoActivate(false);
    UFUNCTION() int ReadTrace() { return Trace; }
}
)AS");
    bool CheckInt(FAutomationTestBase& Test,UObject* Object,const TCHAR* Name,int32 Expected)
    {
        auto* Property=Object?FindFProperty<FIntProperty>(Object->GetClass(),Name):nullptr;
        return Test.TestNotNull(Name,Property)&&Test.TestEqual(Name,Property->GetPropertyValue_InContainer(Object),Expected);
    }
    bool CheckValues(FAutomationTestBase& Test,UObject* Object,bool IsActor)
    {
        if(!Test.TestNotNull(TEXT("Materialized native object"),Object))return false;
        bool Good=CheckInt(Test,Object,TEXT("Trace"),12435);
        Good&=CheckInt(Test,Object,TEXT("ParentValue"),22);
        Good&=CheckInt(Test,Object,TEXT("ChildValue"),36);
        if(IsActor)
        {
            auto* Actor=Cast<AActor>(Object);if(!Test.TestNotNull(TEXT("Native Actor"),Actor))return false;
            Good&=Test.TestTrue(TEXT("CDO/instance native NetPriority follows script defaults"),FMath::IsNearlyEqual(Actor->NetPriority,4.5f));
            Good&=Test.TestTrue(TEXT("CDO/instance method default enables replication"),Actor->GetIsReplicated());
            Good&=Test.TestTrue(TEXT("CDO/instance method default enables movement replication"),Actor->IsReplicatingMovement());
        }
        else
        {
            auto* Component=Cast<UActorComponent>(Object);if(!Test.TestNotNull(TEXT("Native Component"),Component))return false;
            Good&=Test.TestEqual(TEXT("Native default array has each inherited default once"),Component->ComponentTags.Num(),2);
            Good&=Test.TestTrue(TEXT("Native array retains parent default"),Component->ComponentTags.Contains(FName(TEXT("ParentDefault"))));
            Good&=Test.TestTrue(TEXT("Native array retains child default"),Component->ComponentTags.Contains(FName(TEXT("ChildDefault"))));
            Good&=Test.TestFalse(TEXT("CDO/instance native activation method default survives UE initialization"),Component->bAutoActivate);
        }
        return Good;
    }
    bool CheckFamily(FAutomationTestBase& Test,bool IsActor)
    {
        FRuntimeOwner Program;if(!Program.Start(Test,IsActor?ActorSource:ComponentSource))return false;
        UClass* Class=Program.Runtime.FindScriptClass(IsActor?TEXT("AUnifiedConstructionChild"):TEXT("UUnifiedConstructionChild"));
        if(!Test.TestNotNull(TEXT("Published derived script class"),Class))return false;
        UObject* Cdo=Class->GetDefaultObject();
        bool Good=CheckValues(Test,Cdo,IsActor);
        if(IsActor){auto* A=CastChecked<AActor>(Cdo);Test.AddInfo(FString::Printf(TEXT("Unified CDO observation: family=Actor priority=%.1f replicates=%d movement=%d"),A->NetPriority,A->GetIsReplicated()?1:0,A->IsReplicatingMovement()?1:0));}
        else {auto* C=CastChecked<UActorComponent>(Cdo);Test.AddInfo(FString::Printf(TEXT("Unified CDO observation: family=Component tags=%d autoActivate=%d"),C->ComponentTags.Num(),C->bAutoActivate?1:0));}
        FWorldOwner World;if(!Test.TestTrue(TEXT("Real Game World"),World.Create()))return false;
        AActor* Owner=World.World->SpawnActor<AActor>();if(!Test.TestNotNull(TEXT("Real component owner"),Owner))return false;
        TStrongObjectPtr<UActorComponent> Component;
        UObject* Object=nullptr;
        if(IsActor)Object=World.World->SpawnActor<AActor>(Class,FTransform::Identity);
        else {Component.Reset(NewObject<UActorComponent>(Owner,Class));Object=Component.Get();}
        Good&=CheckValues(Test,Object,IsActor);
        if(IsActor&&Object){auto* A=CastChecked<AActor>(Object);Test.AddInfo(FString::Printf(TEXT("Unified instance observation: family=Actor priority=%.1f replicates=%d movement=%d"),A->NetPriority,A->GetIsReplicated()?1:0,A->IsReplicatingMovement()?1:0));}
        else if(Object){auto* C=CastChecked<UActorComponent>(Object);Test.AddInfo(FString::Printf(TEXT("Unified instance observation: family=Component tags=%d autoActivate=%d"),C->ComponentTags.Num(),C->bAutoActivate?1:0));}
        UFunction* Read=Class->FindFunctionByName(TEXT("ReadTrace"));if(!Test.TestNotNull(TEXT("Real reflected read"),Read)||!Object)return false;
        struct FRead {int32 ReturnValue=MIN_int32;} Result;
        Object->ProcessEvent(Read,&Result);Good&=Test.TestEqual(TEXT("Inherited construction/default order through ProcessEvent"),Result.ReturnValue,12435);
        UPackage* Package=CreatePackage(*(TEXT("/Temp/UnifiedConstructionBlueprint_")+Program.Id));Package->SetFlags(RF_Transient);
        TStrongObjectPtr<UBlueprint> Blueprint(FKismetEditorUtilities::CreateBlueprint(Class,Package,FName(*(TEXT("BP_UnifiedConstruction_")+Program.Id)),BPTYPE_Normal,UBlueprint::StaticClass(),UBlueprintGeneratedClass::StaticClass(),TEXT("UnifiedConstruction")));
        if(!Test.TestNotNull(TEXT("Actual Blueprint child"),Blueprint.Get()))return false;
        FKismetEditorUtilities::CompileBlueprint(Blueprint.Get());
        if(!Test.TestNotNull(TEXT("Blueprint generated class"),Blueprint->GeneratedClass.Get()))return false;
        Good&=Test.TestTrue(TEXT("Blueprint compile succeeds"),Blueprint->Status!=BS_Error);
        auto* Trace=FindFProperty<FIntProperty>(Class,TEXT("Trace"));if(!Test.TestNotNull(TEXT("Blueprint inherited trace"),Trace))return false;
        UObject* BlueprintCdo=Blueprint->GeneratedClass->GetDefaultObject();Trace->SetPropertyValue_InContainer(BlueprintCdo,77);
        if(IsActor){CastChecked<AActor>(BlueprintCdo)->NetPriority=7.5f;CastChecked<AActor>(BlueprintCdo)->SetReplicates(false);}
        else {CastChecked<UActorComponent>(BlueprintCdo)->ComponentTags={FName(TEXT("BlueprintDefault"))};CastChecked<UActorComponent>(BlueprintCdo)->bAutoActivate=true;}
        // Direct CDO edits must refresh the same native-property list used by Blueprint compilation.
        CastChecked<UBlueprintGeneratedClass>(Blueprint->GeneratedClass.Get())->UpdateCustomPropertyListForPostConstruction();
        TStrongObjectPtr<UActorComponent> BlueprintComponent;
        UObject* BlueprintObject=nullptr;
        if(IsActor)BlueprintObject=World.World->SpawnActor<AActor>(Blueprint->GeneratedClass,FTransform::Identity);
        else {BlueprintComponent.Reset(NewObject<UActorComponent>(Owner,Blueprint->GeneratedClass));BlueprintObject=BlueprintComponent.Get();}
        if(!Test.TestNotNull(TEXT("Actual Blueprint instance"),BlueprintObject))return false;
        Result.ReturnValue=MIN_int32;BlueprintObject->ProcessEvent(Read,&Result);Good&=Test.TestEqual(TEXT("Authored Blueprint declaration override survives"),Result.ReturnValue,77);
        if(IsActor){Good&=Test.TestTrue(TEXT("Authored Blueprint native property survives"),FMath::IsNearlyEqual(CastChecked<AActor>(BlueprintObject)->NetPriority,7.5f));Good&=Test.TestFalse(TEXT("Authored Blueprint replication override survives"),CastChecked<AActor>(BlueprintObject)->GetIsReplicated());}
        else {auto* BP=CastChecked<UActorComponent>(BlueprintObject);Good&=Test.TestEqual(TEXT("Authored Blueprint array size survives"),BP->ComponentTags.Num(),1);Good&=Test.TestTrue(TEXT("Authored Blueprint array value survives"),BP->ComponentTags.Contains(FName(TEXT("BlueprintDefault"))));Good&=Test.TestTrue(TEXT("Authored Blueprint activation override survives"),BP->bAutoActivate);}
        Good&=CheckInt(Test,Class->GetDefaultObject(),TEXT("Trace"),12435);
        Good&=Test.TestNull(TEXT("No ambient legacy Engine"),FAngelscriptEngine::TryGetCurrentEngine());
        if(Good)Test.AddInfo(FString::Printf(TEXT("Unified construction: family=%s scriptCdoAfterUEProperties=1 inheritedTrace=12435 parent=22 child=36 realWorldInstance=1 processEvent=1 blueprintOverridesPreserved=1 legacyEngine=0"),IsActor?TEXT("Actor"):TEXT("Component")));
        return Good;
    }
    bool CheckFailure(FAutomationTestBase& Test,bool IsActor,bool Defaults)
    {
        FRuntimeOwner Program;
        const FString Name=IsActor?(Defaults?TEXT("AActorDefaultOrderFailure"):TEXT("AActorCtorOrderFailure")):(Defaults?TEXT("UComponentDefaultOrderFailure"):TEXT("UComponentCtorOrderFailure"));
        const FString Body=Defaults?TEXT("default Value = 100 / Zero;"):FString::Printf(TEXT("%s() { Value = 100 / Zero; }"),*Name);
        const FString Source=FString::Printf(TEXT("UCLASS()\nclass %s : %s\n{\n UPROPERTY()\n int Value=7;\n int Zero=0;\n %s\n UFUNCTION()\n int Read(){return Value;}\n}\n"),*Name,IsActor?TEXT("AActor"):TEXT("UActorComponent"),*Body);
        if(!Test.TestTrue(TEXT("Write actual failing source"),Program.Write(Source)))return false;
        Test.AddExpectedError(TEXT("Angelscript: Divide by zero"),EAutomationExpectedErrorFlags::Exact,1);
        Test.AddExpectedError(TEXT("Angelscript: "),EAutomationExpectedErrorFlags::Exact,1);
        const FString FailureFunction=Defaults?Name+TEXT("::__InitDefaults()"):Name+TEXT("::")+Name+TEXT("()");
        Test.AddExpectedError(FailureFunction,EAutomationExpectedErrorFlags::Contains,1);
        if(IsActor)Test.AddExpectedError(TEXT("Angelscript:     (Actor: Default__")+Name+TEXT(" (Label: ")+Name+TEXT("))"),EAutomationExpectedErrorFlags::Exact,1,false);
        Program.Runtime.Start(Program.Request());
        bool Good=Test.TestFalse(TEXT("Failed script CDO is not published"),Program.Runtime.IsReady());
        Good&=Test.TestEqual(TEXT("Failed state"),Program.Runtime.GetState(),EAngelscriptRuntimeState::Failed);
        Good&=Test.TestNull(TEXT("Failed engine released"),Program.Runtime.GetScriptEngine());
        Good&=Test.TestEqual(TEXT("Exactly one failed native engine released"),Program.Runtime.GetNativeEngineReleaseCount(),uint32(1));
        Good&=Test.TestEqual(TEXT("No failed modules published"),Program.Runtime.GetPublishedModuleCount(),0);
        Good&=Test.TestNull(TEXT("No failed script class published"),Program.Runtime.FindScriptClass(*Name));
        Good&=Test.TestNull(TEXT("Failed script package unrooted and retired"),FindObject<UPackage>(nullptr,*Program.Request().ScriptPackageName));
        Good&=Test.TestTrue(TEXT("Failure names exact class"),Program.Runtime.GetDiagnostic().Contains(Name));
        Good&=Test.TestTrue(TEXT("Failure names construction phase"),Program.Runtime.GetDiagnostic().Contains(Defaults?TEXT("defaults"):TEXT("constructor")));
        Good&=Test.TestTrue(TEXT("Failure keeps VM reason"),Program.Runtime.GetDiagnostic().Contains(TEXT("Divide by zero")));
        const FString Fixed=FString::Printf(TEXT("UCLASS()\nclass %s : %s\n{\n UPROPERTY()\n int Value=7;\n %s(){Value+=5;}\n default Value+=100;\n UFUNCTION()\n int Read(){return Value;}\n}\n"),*Name,IsActor?TEXT("AActor"):TEXT("UActorComponent"),*Name);
        Program.Runtime.Stop();if(!Test.TestTrue(TEXT("Write corrected source"),Program.Write(Fixed)))return false;
        Program.Runtime.Start(Program.Request());if(!Test.TestTrue(*Program.Runtime.GetDiagnostic(),Program.Runtime.IsReady()))return false;
        UClass* Class=Program.Runtime.FindScriptClass(*Name);if(!Test.TestNotNull(TEXT("Corrected class published"),Class))return false;
        Good&=CheckInt(Test,Class->GetDefaultObject(),TEXT("Value"),112);
        Good&=Test.TestEqual(TEXT("Corrected source creates a fresh engine"),Program.Runtime.GetNativeEngineCreateCount(),uint32(2));
        Good&=Test.TestEqual(TEXT("Retry retains exact prior release count"),Program.Runtime.GetNativeEngineReleaseCount(),uint32(1));
        Good&=Test.TestNull(TEXT("Failure and retry do not activate legacy Engine"),FAngelscriptEngine::TryGetCurrentEngine());
        if(Good)Test.AddInfo(FString::Printf(TEXT("Unified construction failure: family=%s phase=%s candidateRejected=1 engineReleased=1 packageRetired=1 correctedRetry=112 legacyEngine=0"),IsActor?TEXT("Actor"):TEXT("Component"),Defaults?TEXT("defaults"):TEXT("constructor")));
        return Good;
    }
TEST_CLASS_WITH_FLAGS(ActorComponentConstruction,"Angelscript.UnitTest.Runtime",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
{
    TEST_METHOD(ActorCdoAndWorldInstancesFollowObjectOrder){ASSERT_THAT(IsTrue(CheckFamily(*TestRunner,true)));}
    TEST_METHOD(ComponentCdoAndWorldInstancesFollowObjectOrder){ASSERT_THAT(IsTrue(CheckFamily(*TestRunner,false)));}
    TEST_METHOD(ActorCdoConstructorFailureRejectsGenerationAndRetries){ASSERT_THAT(IsTrue(CheckFailure(*TestRunner,true,false)));}
    TEST_METHOD(ComponentCdoConstructorFailureRejectsGenerationAndRetries){ASSERT_THAT(IsTrue(CheckFailure(*TestRunner,false,false)));}
    TEST_METHOD(ActorCdoDefaultsFailureRejectsGenerationAndRetries){ASSERT_THAT(IsTrue(CheckFailure(*TestRunner,true,true)));}
    TEST_METHOD(ComponentCdoDefaultsFailureRejectsGenerationAndRetries){ASSERT_THAT(IsTrue(CheckFailure(*TestRunner,false,true)));}
};
}
#endif
