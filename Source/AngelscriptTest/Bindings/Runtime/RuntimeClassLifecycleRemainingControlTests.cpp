#include "CQTest.h"
#include "Engine/Blueprint.h"
#include "Engine/BlueprintGeneratedClass.h"
#include "Kismet2/KismetEditorUtilities.h"
#include "UObject/Package.h"
#include "Subsystem/ScriptWorldSubsystem.h"
#include "Subsystem/ScriptGameInstanceSubsystem.h"
#include "Slate/SObjectWidget.h"
#include "Layout/Geometry.h"
#include "Widgets/SWidget.h"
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
namespace AngelscriptClassLifecycleRemainingControlTests
{
    struct FLifecycleFixture
    {
        const FString Id=FGuid::NewGuid().ToString(EGuidFormats::Digits);
        const FString Root=FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("AgentTemp/ue-integration/class-lifecycle-remaining-controls")/Id);
        FAngelscriptRuntime Runtime;
        TStrongObjectPtr<UGameInstance> Instance;
        UWorld* World=nullptr;
        FString Error;
        bool Load(const FString& Source,const TCHAR* Filename)
        {
            if(!IFileManager::Get().MakeDirectory(*Root,true)||!FFileHelper::SaveStringToFile(Source,*(Root/Filename)))
            {Error=TEXT("Could not write old component source");return false;}
            FAngelscriptRuntimeStartupRequest Request{true,true};Request.SourceRoots.Add(Root);
            Request.ScriptPackageName=TEXT("/Script/ASLifecycleRemainingControl_")+Id;
            Runtime.Start(Request);Error=Runtime.GetDiagnostic();return Runtime.IsReady();
        }
        bool CreateWorld()
        {
            if(World)return true;
            if(!GEngine){Error=TEXT("Missing engine");return false;}
            Instance.Reset(NewObject<UGameInstance>(GEngine));
            Instance->InitializeStandalone(FName(*(TEXT("ASLifecycleRemainingControl_")+Id)),GetTransientPackage());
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
        ~FLifecycleFixture()
        {
            if(!World)return;
            if(World->HasBegunPlay())World->EndPlay(EEndPlayReason::Quit);
            if(!World->bIsTearingDown)World->BeginTearingDown();
            if(Instance)Instance->Shutdown();
            GEngine->ShutdownWorldNetDriver(World);World->DestroyWorld(false);GEngine->DestroyWorldContext(World);
        }
    };

    bool ResolveProperty(FAutomationTestBase& Test,UObject*& Object,FStringView Path,FProperty*& Out)
    {
        TArray<FString> Parts;FString(Path).ParseIntoArray(Parts,TEXT("."),false);Out=nullptr;
        for(int32 Index=0;Index<Parts.Num();++Index)
        {
            if(!Test.TestNotNull(TEXT("Property path object"),Object))return false;
            Out=FindFProperty<FProperty>(Object->GetClass(),FName(*Parts[Index]));
            if(!Test.TestNotNull(*FString(Path),Out))return false;
            if(Index+1<Parts.Num())
            {
                const auto* Link=CastField<FObjectPropertyBase>(Out);
                if(!Test.TestNotNull(TEXT("Intermediate object property"),Link))return false;
                Object=Link->GetObjectPropertyValue_InContainer(Object);
            }
        }
        return Out!=nullptr;
    }
    template<typename PropertyType,typename ValueType>
    bool VerifyByPath(FAutomationTestBase& Test,UObject* Object,FStringView Path,const ValueType& Expected,const TCHAR* Message)
    {
        FProperty* Found=nullptr;if(!ResolveProperty(Test,Object,Path,Found))return false;
        const auto* Property=CastField<PropertyType>(Found);
        return Test.TestNotNull(Message,Property)&&Test.TestEqual(Message,Property->GetPropertyValue_InContainer(Object),Expected);
    }
    bool GetObjectByPath(FAutomationTestBase& Test,UObject* Object,FStringView Path,UObject*& Out)
    {
        Out=nullptr;FProperty* Found=nullptr;if(!ResolveProperty(Test,Object,Path,Found))return false;
        const auto* Property=CastField<FObjectPropertyBase>(Found);
        if(!Test.TestNotNull(TEXT("Object property"),Property))return false;
        Out=Property->GetObjectPropertyValue_InContainer(Object);return true;
    }
    struct FNativeVoidInvoker
    {
        UObject* Object;UFunction* Function;
        FNativeVoidInvoker(FAutomationTestBase&,UObject* Target,FName Name)
            :Object(Target),Function(Target?Target->FindFunction(Name):nullptr){}
        bool IsValid()const{return Object&&Function&&Function->NumParms==0;}
        bool Call(){if(!IsValid())return false;Object->ProcessEvent(Function,nullptr);return true;}
    };
    void DispatchComponentTick(UActorComponent& Component,float DeltaTime,int32 Count)
    {for(int32 Index=0;Index<Count;++Index)Component.TickComponent(DeltaTime,LEVELTICK_All,&Component.PrimaryComponentTick);}
    bool CompileAndExpectFailure(FAutomationTestBase& Test,const TCHAR* Label,const FString& Source,const TCHAR*,TConstArrayView<FString> Diagnostics)
    {
        const bool ClassGenErrors=FString(Label)!=TEXT("ASCoverageLifecycleComponentUnsupportedTickSurface");
        if(ClassGenErrors)Test.AddExpectedError(TEXT("Angelscript: An error was encountered during angelscript hot reload. Keeping old angelscript code active."),EAutomationExpectedErrorFlags::Contains,1);
        FLifecycleFixture Candidate;const bool Ready=Candidate.Load(Source,TEXT("LifecycleBoundary.as"));
        Test.AddInfo(FString::Printf(TEXT("Original remaining lifecycle boundary [%s] Ready=%d State=%d Diagnostic=%s"),Label,Ready,static_cast<int32>(Candidate.Runtime.GetState()),*Candidate.Error));
        bool Passed=Test.TestFalse(TEXT("Original unsupported lifecycle source must fail"),Ready);
        Passed=Test.TestEqual(TEXT("Failed lifecycle candidate"),Candidate.Runtime.GetState(),EAngelscriptRuntimeState::Failed)&&Passed;
        Passed=Test.TestEqual(TEXT("Boundary source discovered"),Candidate.Runtime.GetDiscoveredSourceCount(),1)&&Passed;
        Passed=Test.TestEqual(TEXT("Rejected source cannot publish a module"),Candidate.Runtime.GetPublishedModuleCount(),0)&&Passed;
        Passed=Test.TestNull(TEXT("Rejected source cannot expose an engine"),Candidate.Runtime.GetScriptEngine())&&Passed;
        for(const FString& Diagnostic:Diagnostics)Passed=Test.TestTrue(*FString::Printf(TEXT("Original lifecycle diagnostic: %s"),*Diagnostic),Candidate.Error.Contains(Diagnostic))&&Passed;
        return Passed;
    }


    UClass* LoadClass(FAutomationTestBase& Test,FLifecycleFixture& Fixture,const TCHAR* Source,const TCHAR* Name)
    {
        if(!Fixture.Load(Source,TEXT("LifecycleControl.as"))){Test.AddError(Fixture.Error);return nullptr;}
        UClass* Class=Fixture.Runtime.FindScriptClass(Name);Test.TestNotNull(TEXT("Published lifecycle probe"),Class);return Class;
    }
    int32 Int(UObject* Object,const TCHAR* Name)
    {const auto* P=Object?FindFProperty<FIntProperty>(Object->GetClass(),Name):nullptr;return P?P->GetPropertyValue_InContainer(Object):MIN_int32;}
    double Number(UObject* Object,const TCHAR* Name)
    {const auto* P=Object?FindFProperty<FDoubleProperty>(Object->GetClass(),Name):nullptr;return P?P->GetPropertyValue_InContainer(Object):-1.0;}
    bool CallBool(FAutomationTestBase& Test,UObject* Object,const TCHAR* Name)
    {
        UFunction* Function=Object?Object->FindFunction(Name):nullptr;
        if(!Test.TestNotNull(TEXT("Query probe function"),Function))return false;
        auto* Result=CastField<FBoolProperty>(Function->GetReturnProperty());
        if(!Test.TestNotNull(TEXT("Bool query result"),Result)||!Test.TestEqual(TEXT("Only return parameter"),Function->NumParms,uint8(1)))return false;
        FStructOnScope Memory(Function);Object->ProcessEvent(Function,Memory.GetStructMemory());
        return Result->GetPropertyValue_InContainer(Memory.GetStructMemory());
    }
    const TCHAR* SubsystemSource=TEXT(R"AS(
UCLASS()
class UWorldLifecycleControl : UScriptWorldSubsystem
{
    UPROPERTY() int InitializeCount = 0;
    UPROPERTY() int PostInitializeCount = 0;
    UPROPERTY() int BeginCount = 0;
    UPROPERTY() int TickCount = 0;
    UPROPERTY() int DeinitializeCount = 0;
    UPROPERTY() float TotalDelta = 0.0f;
    UFUNCTION(BlueprintOverride) void Initialize(){InitializeCount++;}
    UFUNCTION(BlueprintOverride) void PostInitialize(){PostInitializeCount++;}
    UFUNCTION() bool GeneratedGetResolvesSelf(){return UWorldLifecycleControl::Get()==this;}
    UFUNCTION() bool InvalidQueryClassesReturnNull()
    {return USubsystemLibrary::GetWorldSubsystem(nullptr)==nullptr && USubsystemLibrary::GetGameInstanceSubsystem(nullptr)==nullptr
        && USubsystemLibrary::GetWorldSubsystem(UObject::StaticClass())==nullptr && USubsystemLibrary::GetGameInstanceSubsystem(UObject::StaticClass())==nullptr;}
    UFUNCTION(BlueprintOverride) void OnWorldBeginPlay(){BeginCount++;}
    UFUNCTION(BlueprintOverride) void Tick(float DeltaTime){TickCount++;TotalDelta+=DeltaTime;}
    UFUNCTION(BlueprintOverride) void Deinitialize(){DeinitializeCount++;}
}
UCLASS()
class UGameInstanceLifecycleControl : UScriptGameInstanceSubsystem
{
    UPROPERTY() int InitializeCount = 0;
    UPROPERTY() int TickCount = 0;
    UPROPERTY() int DeinitializeCount = 0;
    UPROPERTY() float TotalDelta = 0.0f;
    UFUNCTION(BlueprintOverride) void Initialize(){InitializeCount++;}
    UFUNCTION() bool GeneratedGetResolvesSelf(){return UGameInstanceLifecycleControl::Get()==this;}
    UFUNCTION(BlueprintOverride) void Tick(float DeltaTime){TickCount++;TotalDelta+=DeltaTime;}
    UFUNCTION(BlueprintOverride) void Deinitialize(){DeinitializeCount++;}
}
)AS");
TEST_CLASS_WITH_FLAGS(ClassLifecycleRemainingControls,"Angelscript.UnitTest.Runtime",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
{
    TEST_METHOD(WorldTicksComponentAndDestroyEndsPlayOnce)
    {
        FLifecycleFixture Fixture;
        UClass* Class=LoadClass(*TestRunner,Fixture,TEXT(R"AS(
UCLASS()
class UTickLifeControl : UActorComponent
{
    UPROPERTY() int BeginCount = 0;
    UPROPERTY() int TickCount = 0;
    UPROPERTY() int EndCount = 0;
    UPROPERTY() float TotalDelta = 0.0f;
    UPROPERTY() bool EndWasDestroyed = false;
    UFUNCTION(BlueprintOverride) void BeginPlay(){BeginCount++;}
    UFUNCTION(BlueprintOverride) void Tick(float DeltaTime){TickCount++;TotalDelta+=DeltaTime;}
    UFUNCTION(BlueprintOverride) void EndPlay(EEndPlayReason Reason){EndCount++;EndWasDestroyed=Reason==EEndPlayReason::Destroyed;}
}
UCLASS()
class AComponentLifeControl : AActor
{
    UPROPERTY(DefaultComponent,RootComponent) USceneComponent Root;
    UPROPERTY(DefaultComponent) UTickLifeControl Life;
}
)AS"),TEXT("AComponentLifeControl"));if(!Class)return;
        AActor* Actor=Fixture.Spawn(Class);ASSERT_THAT(IsNotNull(Actor));
        UObject* Value=nullptr;if(!GetObjectByPath(*TestRunner,Actor,TEXT("Life"),Value))return;
        UActorComponent* Component=Cast<UActorComponent>(Value);ASSERT_THAT(IsNotNull(Component));
        TestRunner->TestTrue(TEXT("Registered before BeginPlay"),Component->IsRegistered());
        TestRunner->TestEqual(TEXT("Owner before BeginPlay"),Component->GetOwner(),Actor);
        TestRunner->TestEqual(TEXT("No premature BeginPlay"),Int(Component,TEXT("BeginCount")),0);
        Fixture.BeginPlay();Fixture.TickWorld(0.125f,4);
        TestRunner->TestEqual(TEXT("Component BeginPlay once"),Int(Component,TEXT("BeginCount")),1);
        TestRunner->TestEqual(TEXT("Four actual World component ticks"),Int(Component,TEXT("TickCount")),4);
        TestRunner->TestEqual(TEXT("Delta across real ticks"),Number(Component,TEXT("TotalDelta")),0.5);
        Component->DestroyComponent();
        TestRunner->TestEqual(TEXT("Component EndPlay once"),Int(Component,TEXT("EndCount")),1);
        VerifyByPath<FBoolProperty,bool>(*TestRunner,Component,TEXT("EndWasDestroyed"),true,TEXT("Destroyed reason"));
        TestRunner->TestFalse(TEXT("Destroyed component unregistered"),Component->IsRegistered());
        Component->DestroyComponent();Fixture.TickWorld(0.125f,2);
        TestRunner->TestEqual(TEXT("No repeated EndPlay"),Int(Component,TEXT("EndCount")),1);
        TestRunner->TestEqual(TEXT("No ticks after destruction"),Int(Component,TEXT("TickCount")),4);
    }
    TEST_METHOD(ThreeLevelSuperCallsPreserveTickAndEndPlayOrder)
    {
        FLifecycleFixture Fixture;
        UClass* Class=LoadClass(*TestRunner,Fixture,TEXT(R"AS(
UCLASS()
class ABaseLifeControl : AActor
{
    UPROPERTY(DefaultComponent,RootComponent) USceneComponent Root;
    UPROPERTY() int BeginOrder = 0;
    UPROPERTY() int TickOrder = 0;
    UPROPERTY() int EndOrder = 0;
    UPROPERTY() int TickCount = 0;
    UPROPERTY() float DeltaTotal = 0.0f;
    UFUNCTION(BlueprintOverride) void BeginPlay(){BeginOrder=BeginOrder*10+1;}
    UFUNCTION(BlueprintOverride) void Tick(float DeltaTime){TickOrder=TickOrder*10+1;TickCount++;DeltaTotal+=DeltaTime;}
    UFUNCTION(BlueprintOverride) void EndPlay(EEndPlayReason Reason){EndOrder=EndOrder*10+1;}
}
UCLASS()
class AMiddleLifeControl : ABaseLifeControl
{
    UFUNCTION(BlueprintOverride) void BeginPlay(){Super::BeginPlay();BeginOrder=BeginOrder*10+2;}
    UFUNCTION(BlueprintOverride) void Tick(float DeltaTime){Super::Tick(DeltaTime);TickOrder=TickOrder*10+2;}
    UFUNCTION(BlueprintOverride) void EndPlay(EEndPlayReason Reason){Super::EndPlay(Reason);EndOrder=EndOrder*10+2;}
}
UCLASS()
class ADeepLifeControl : AMiddleLifeControl
{
    UFUNCTION(BlueprintOverride) void BeginPlay(){Super::BeginPlay();BeginOrder=BeginOrder*10+3;}
    UFUNCTION(BlueprintOverride) void Tick(float DeltaTime){Super::Tick(DeltaTime);TickOrder=TickOrder*10+3;}
    UFUNCTION(BlueprintOverride) void EndPlay(EEndPlayReason Reason){Super::EndPlay(Reason);EndOrder=EndOrder*10+3;}
}
)AS"),TEXT("ADeepLifeControl"));if(!Class)return;
        AActor* Actor=Fixture.Spawn(Class);ASSERT_THAT(IsNotNull(Actor));Fixture.BeginPlay();
        TestRunner->TestEqual(TEXT("BeginPlay base-middle-deep order"),Int(Actor,TEXT("BeginOrder")),123);
        Fixture.TickWorld(0.25f,2);
        TestRunner->TestEqual(TEXT("Two actual World ticks traverse all levels"),Int(Actor,TEXT("TickOrder")),123123);
        TestRunner->TestEqual(TEXT("Base tick count"),Int(Actor,TEXT("TickCount")),2);
        TestRunner->TestEqual(TEXT("Base receives native delta"),Number(Actor,TEXT("DeltaTotal")),0.5);
        TestRunner->TestTrue(TEXT("Destroy native Actor"),Actor->Destroy());
        TestRunner->TestEqual(TEXT("EndPlay base-middle-deep order"),Int(Actor,TEXT("EndOrder")),123);
        Fixture.TickWorld(0.25f,1);TestRunner->TestEqual(TEXT("No tick after destroy"),Int(Actor,TEXT("TickCount")),2);
    }
    TEST_METHOD(SlateConstructTickAndReleaseReachScriptWidget)
    {
        FLifecycleFixture Fixture;
        UClass* Class=LoadClass(*TestRunner,Fixture,TEXT(R"AS(
UCLASS()
class UWidgetLifeControl : UUserWidget
{
    UPROPERTY() int ConstructCount = 0;
    UPROPERTY() int DestructCount = 0;
    UPROPERTY() int TickCount = 0;
    UPROPERTY() float DeltaTotal = 0.0f;
    UFUNCTION(BlueprintOverride) void Construct(){ConstructCount++;}
    UFUNCTION(BlueprintOverride) void Destruct(){DestructCount++;}
    UFUNCTION(BlueprintOverride) void Tick(FGeometry Geometry,float DeltaTime){TickCount++;DeltaTotal+=DeltaTime;}
}
)AS"),TEXT("UWidgetLifeControl"));if(!Class)return;
        TStrongObjectPtr<UUserWidget> Widget(NewObject<UUserWidget>(GetTransientPackage(),Class));
        ASSERT_THAT(IsNotNull(Widget.Get()));TestRunner->TestTrue(TEXT("Initialize widget"),Widget->Initialize());
        TestRunner->TestFalse(TEXT("Repeated initialize is idempotent"),Widget->Initialize());
        TSharedRef<SWidget> Slate=Widget->TakeWidget();
        TestRunner->TestEqual(TEXT("Actual Slate object wrapper"),Slate->GetType(),FName(TEXT("SObjectWidget")));
        if(Slate->GetType()!=FName(TEXT("SObjectWidget")))return;
        TSharedRef<SObjectWidget> Wrapper=StaticCastSharedRef<SObjectWidget>(Slate);
        TestRunner->TestEqual(TEXT("Construct from TakeWidget"),Int(Widget.Get(),TEXT("ConstructCount")),1);
        const FGeometry Geometry=FGeometry::MakeRoot(FVector2f(80.0f,40.0f),FSlateLayoutTransform());
        Wrapper->Tick(Geometry,1.0,0.125f);Wrapper->Tick(Geometry,1.125,0.125f);
        TestRunner->TestEqual(TEXT("Slate forwards two native ticks"),Int(Widget.Get(),TEXT("TickCount")),2);
        TestRunner->TestEqual(TEXT("Native widget delta preserved"),Number(Widget.Get(),TEXT("DeltaTotal")),0.25);
        Wrapper->ResetWidget();TestRunner->TestEqual(TEXT("NativeDestruct on Slate release"),Int(Widget.Get(),TEXT("DestructCount")),1);
        Wrapper->ResetWidget();Wrapper->Tick(Geometry,1.25,0.125f);
        TestRunner->TestEqual(TEXT("Released wrapper cannot destruct again"),Int(Widget.Get(),TEXT("DestructCount")),1);
        TestRunner->TestEqual(TEXT("Released wrapper cannot tick script"),Int(Widget.Get(),TEXT("TickCount")),2);
    }
    TEST_METHOD(PrimaryComponentTickDefaultRemainsIndependentlyRejected)
    {
        FLifecycleFixture Candidate;
        const bool Ready=Candidate.Load(TEXT(R"AS(
UCLASS() class UTickDefaultBoundaryControl : UActorComponent
{
    default PrimaryComponentTick.bCanEverTick=true;
}
)AS"),TEXT("TickDefaultBoundary.as"));
        TestRunner->AddInfo(FString::Printf(TEXT("Independent Tick default boundary Ready=%d State=%d Diagnostic=%s"),Ready,static_cast<int32>(Candidate.Runtime.GetState()),*Candidate.Error));
        TestRunner->TestFalse(TEXT("Direct native Tick flag default stays unsupported"),Ready);
        TestRunner->TestEqual(TEXT("Failed isolated Tick default"),Candidate.Runtime.GetState(),EAngelscriptRuntimeState::Failed);
        TestRunner->TestEqual(TEXT("One isolated source"),Candidate.Runtime.GetDiscoveredSourceCount(),1);
        TestRunner->TestEqual(TEXT("No failed module publication"),Candidate.Runtime.GetPublishedModuleCount(),0);
        TestRunner->TestNull(TEXT("No failed candidate engine"),Candidate.Runtime.GetScriptEngine());
        TestRunner->TestTrue(TEXT("PrimaryComponentTick remains unresolved"),Candidate.Error.Contains(TEXT("unresolved-reference:PrimaryComponentTick")));
        TestRunner->TestTrue(TEXT("bCanEverTick remains unresolved"),Candidate.Error.Contains(TEXT("unresolved-member:bCanEverTick")));
    }
    TEST_METHOD(SubsystemDispatchUsesExactOwnerAcrossRuntimesAndRetirement)
    {
        FLifecycleFixture First,Second;
        UClass* FirstClass=LoadClass(*TestRunner,First,SubsystemSource,TEXT("UWorldLifecycleControl"));if(!FirstClass)return;
        UClass* SecondClass=LoadClass(*TestRunner,Second,SubsystemSource,TEXT("UWorldLifecycleControl"));if(!SecondClass)return;
        TestRunner->TestNotEqual(TEXT("Separate published classes"),FirstClass,SecondClass);
        ASSERT_THAT(IsTrue(First.CreateWorld()));ASSERT_THAT(IsTrue(Second.CreateWorld()));
        auto* One=Cast<UScriptWorldSubsystem>(First.World->GetSubsystemBase(FirstClass));
        auto* Two=Cast<UScriptWorldSubsystem>(Second.World->GetSubsystemBase(SecondClass));
        TestRunner->TestNotNull(TEXT("First owner subsystem"),One);TestRunner->TestNotNull(TEXT("Second owner subsystem"),Two);if(!One||!Two)return;
        TestRunner->TestTrue(TEXT("First owner available without ambient Engine"),One->CanCallScriptFunctions());
        TestRunner->TestTrue(TEXT("Second owner available without ambient Engine"),Two->CanCallScriptFunctions());
        FAngelscriptEngine* Other=FAngelscriptEngine::TryGetByScriptEngine(Second.Runtime.GetScriptEngine());
        ASSERT_THAT(IsNotNull(Other));
        UPackage* Package=CreatePackage(*(TEXT("/Temp/SubsystemOwner_")+First.Id));Package->SetFlags(RF_Transient);
        TStrongObjectPtr<UBlueprint> Blueprint(FKismetEditorUtilities::CreateBlueprint(FirstClass,Package,
            FName(*(TEXT("BP_SubsystemOwner_")+First.Id)),BPTYPE_Normal,UBlueprint::StaticClass(),UBlueprintGeneratedClass::StaticClass(),TEXT("RuntimeSubsystemOwner")));
        ASSERT_THAT(IsNotNull(Blueprint.Get()));FKismetEditorUtilities::CompileBlueprint(Blueprint.Get());
        ASSERT_THAT(IsNotNull(Blueprint->GeneratedClass));ASSERT_THAT(IsTrue(Blueprint->Status!=BS_Error));
        TStrongObjectPtr<UScriptWorldSubsystem> BlueprintObject(NewObject<UScriptWorldSubsystem>(First.World,Blueprint->GeneratedClass));
        ASSERT_THAT(IsNotNull(BlueprintObject.Get()));
        TestRunner->TestTrue(TEXT("Blueprint descendant resolves first script owner without ambient Engine"),BlueprintObject->CanCallScriptFunctions());

        {
            FAngelscriptEngineScope OtherScope(*Other,Second.World);
            TestRunner->TestTrue(TEXT("Different ambient Engine cannot block actual owner"),One->CanCallScriptFunctions());
            One->Tick(0.25f);BlueprintObject->Tick(0.125f);
        }
        TestRunner->TestEqual(TEXT("Blueprint descendant dispatches through exact owner"),Int(BlueprintObject.Get(),TEXT("TickCount")),1);
        TestRunner->TestTrue(TEXT("First World query remains owner-local"),CallBool(*TestRunner,One,TEXT("GeneratedGetResolvesSelf")));
        TestRunner->TestTrue(TEXT("Second World query remains owner-local"),CallBool(*TestRunner,Two,TEXT("GeneratedGetResolvesSelf")));
        TestRunner->TestEqual(TEXT("Only first target receives tick"),Int(One,TEXT("TickCount")),1);
        TestRunner->TestEqual(TEXT("Second target untouched"),Int(Two,TEXT("TickCount")),0);
        Two->Tick(0.125f);TestRunner->TestEqual(TEXT("Second target uses its own Engine"),Int(Two,TEXT("TickCount")),1);
        Second.Runtime.Stop();
        TestRunner->TestFalse(TEXT("Retired subsystem cannot call released Engine"),Two->CanCallScriptFunctions());
        TestRunner->TestFalse(TEXT("Retired subsystem CDO cannot be created"),SecondClass->GetDefaultObject<UScriptWorldSubsystem>()->ShouldCreateSubsystem(Second.World));
        TestRunner->TestTrue(TEXT("First owner survives another Runtime stop"),One->CanCallScriptFunctions());
        Two->Tick(0.125f);One->Tick(0.25f);
        TestRunner->TestEqual(TEXT("First Engine remains callable"),Int(One,TEXT("TickCount")),2);
        TestRunner->TestEqual(TEXT("Retired native property retains last value"),Int(Two,TEXT("TickCount")),1);
        TestRunner->TestNull(TEXT("Ambient Engine restored"),FAngelscriptEngine::TryGetCurrentEngine());
    }
    TEST_METHOD(NativeCollectionsCreateAndInitializeScriptSubsystemsWithoutAmbientEngine)
    {
        FLifecycleFixture Fixture;
        UClass* WorldClass=LoadClass(*TestRunner,Fixture,SubsystemSource,TEXT("UWorldLifecycleControl"));if(!WorldClass)return;
        UClass* GameClass=Fixture.Runtime.FindScriptClass(TEXT("UGameInstanceLifecycleControl"));ASSERT_THAT(IsNotNull(GameClass));
        TestRunner->TestNull(TEXT("No ambient legacy Engine"),FAngelscriptEngine::TryGetCurrentEngine());
        ASSERT_THAT(IsTrue(Fixture.CreateWorld()));
        auto* WorldSubsystem=Cast<UScriptWorldSubsystem>(Fixture.World->GetSubsystemBase(WorldClass));
        auto* GameSubsystem=Cast<UScriptGameInstanceSubsystem>(Fixture.Instance->GetSubsystemBase(GameClass));
        TestRunner->TestNotNull(TEXT("World collection created script subsystem"),WorldSubsystem);
        TestRunner->TestNotNull(TEXT("GameInstance collection created script subsystem"),GameSubsystem);
        if(!WorldSubsystem||!GameSubsystem)return;
        TestRunner->TestTrue(TEXT("Generated World Get returns exact collection instance"),CallBool(*TestRunner,WorldSubsystem,TEXT("GeneratedGetResolvesSelf")));
        TestRunner->TestTrue(TEXT("Generated GameInstance Get returns exact collection instance"),CallBool(*TestRunner,GameSubsystem,TEXT("GeneratedGetResolvesSelf")));
        TestRunner->TestTrue(TEXT("Null and wrong class queries return null"),CallBool(*TestRunner,WorldSubsystem,TEXT("InvalidQueryClassesReturnNull")));
        TestRunner->TestEqual(TEXT("World Initialize once"),Int(WorldSubsystem,TEXT("InitializeCount")),1);
        TestRunner->TestEqual(TEXT("World PostInitialize once"),Int(WorldSubsystem,TEXT("PostInitializeCount")),1);
        TestRunner->TestEqual(TEXT("GameInstance Initialize once"),Int(GameSubsystem,TEXT("InitializeCount")),1);
        Fixture.BeginPlay();TestRunner->TestEqual(TEXT("Real World BeginPlay reaches subsystem"),Int(WorldSubsystem,TEXT("BeginCount")),1);
        WorldSubsystem->Tick(0.125f);GameSubsystem->Tick(0.25f);
        TestRunner->TestEqual(TEXT("World native Tick"),Int(WorldSubsystem,TEXT("TickCount")),1);
        TestRunner->TestEqual(TEXT("GameInstance native Tick"),Int(GameSubsystem,TEXT("TickCount")),1);
        TestRunner->TestEqual(TEXT("World delta"),Number(WorldSubsystem,TEXT("TotalDelta")),0.125);
        TestRunner->TestEqual(TEXT("GameInstance delta"),Number(GameSubsystem,TEXT("TotalDelta")),0.25);
        Fixture.Instance->Shutdown();
        TestRunner->TestEqual(TEXT("GameInstance collection deinitializes once"),Int(GameSubsystem,TEXT("DeinitializeCount")),1);
        Fixture.World->EndPlay(EEndPlayReason::Quit);
        Fixture.World->DestroyWorld(false);GEngine->DestroyWorldContext(Fixture.World);Fixture.World=nullptr;
        TestRunner->TestEqual(TEXT("World collection deinitializes once"),Int(WorldSubsystem,TEXT("DeinitializeCount")),1);
    }
};
}
#endif
