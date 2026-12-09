#include "BindTestHarness.h"
#include "Game/HeadlessGameWorld.h"
#include "Core/AngelscriptEngine.h"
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
namespace AngelscriptComponentLifecycleTests
{
    struct FComponentLifecycleFixture
    {
        const FString Id=FGuid::NewGuid().ToString(EGuidFormats::Digits);
        const FString Root=FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("AgentTemp/ue-integration/restored-component-lifecycle")/Id);
        FAngelscriptEngine Runtime;
        TStrongObjectPtr<UGameInstance> Instance;
        UWorld* World=nullptr;
        FString Error;
        bool Load(const FString& Source,const TCHAR* Filename)
        {
            if(!IFileManager::Get().MakeDirectory(*Root,true)||!FFileHelper::SaveStringToFile(Source,*(Root/Filename)))
            {Error=TEXT("Could not write old component source");return false;}
            FAngelscriptEngineStartupRequest Request{true,true};Request.SourceRoots.Add(Root);
            Request.ScriptPackageName=TEXT("/Script/ASComponentLifecycle_")+Id;
            Runtime.Start(Request);Error=Runtime.GetDiagnostic();return Runtime.IsReady();
        }
        bool CreateWorld()
        {
            if(World)return true;
            if(!GEngine){Error=TEXT("Missing engine");return false;}
            Instance.Reset(NewObject<UGameInstance>(GEngine));
            AngelscriptBindTests::InitializeHeadlessStandalone(Instance, FName(*(TEXT("ASComponentLifecycle_")+Id)),GetTransientPackage());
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
        ~FComponentLifecycleFixture()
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
    struct FComponentLifecycleWorld
    {
        FComponentLifecycleFixture& Fixture;
        explicit FComponentLifecycleWorld(FComponentLifecycleFixture& In):Fixture(In){}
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
        FComponentLifecycleFixture Candidate;
        const bool Ready=Candidate.Load(Source,TEXT("ComponentBoundary.as"));
        Test.AddInfo(FString::Printf(TEXT("Original component boundary [%s] Ready=%d State=%d Diagnostic=%s"),Label,Ready,static_cast<int32>(Candidate.Runtime.GetState()),*Candidate.Error));
        bool Passed=Test.TestFalse(TEXT("Original unsupported component source must fail"),Ready);
        Passed=Test.TestEqual(TEXT("Rejected Runtime state"),Candidate.Runtime.GetState(),EAngelscriptEngineState::Failed)&&Passed;
        Passed=Test.TestEqual(TEXT("Rejected source discovered"),Candidate.Runtime.GetDiscoveredSourceCount(),1)&&Passed;
        Passed=Test.TestEqual(TEXT("Rejected source cannot publish a module"),Candidate.Runtime.GetPublishedModuleCount(),0)&&Passed;
        Passed=Test.TestNull(TEXT("Rejected source cannot expose an engine"),Candidate.Runtime.GetScriptEngine())&&Passed;
        for(const FString& Diagnostic:Diagnostics)Passed=Test.TestTrue(*FString::Printf(TEXT("Original boundary diagnostic: %s"),*Diagnostic),Candidate.Error.Contains(Diagnostic))&&Passed;
        return Passed;
    }
    bool ExpectUnsupportedComponentTickSurface(FAutomationTestBase& Test,const TCHAR* ModuleName)
    {
        const bool Original=RejectOriginalSource(Test,ModuleName,TEXT(R"AS(
			UCLASS()
			class UCoverageUnsupportedTickSurfaceComponent : UActorComponent
			{
				UCoverageUnsupportedTickSurfaceComponent()
				{
					PrimaryComponentTick.bCanEverTick = true;
				}

				UFUNCTION(BlueprintOverride)
				void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction& ThisTickFunction)
				{
				}
			}
			)AS"),{TEXT("invalid-callable-parameter:UCoverageUnsupportedTickSurfaceComponent::TickComponent_Implementation:1")},false);
        const bool Flag=RejectOriginalSource(Test,TEXT("isolated-default-tick-flag"),TEXT(R"AS(
UCLASS() class UTickFlagBoundary:UActorComponent
{
 UTickFlagBoundary()
 {
  PrimaryComponentTick.bCanEverTick=true;
 }
}
)AS"),{TEXT("unresolved-reference:PrimaryComponentTick"),TEXT("unresolved-member:bCanEverTick")},false);
        return Original&&Flag;
    }
    bool ExpectUnsupportedNativeComponentCallbacks(FAutomationTestBase& Test,const TCHAR* ModuleName)
    {return RejectOriginalSource(Test,ModuleName,TEXT(R"AS(
			UCLASS()
			class UCoverageUnsupportedNativeComponentCallbacks : UActorComponent
			{
				UFUNCTION(BlueprintOverride)
				void OnComponentCreated()
				{
				}

				UFUNCTION(BlueprintOverride)
				void InitializeComponent()
				{
				}

				UFUNCTION(BlueprintOverride)
				void UninitializeComponent()
				{
				}

				UFUNCTION(BlueprintOverride)
				void OnComponentDestroyed(bool bDestroyingHierarchy)
				{
				}
			}
			)AS"),{TEXT("BlueprintOverride method OnComponentCreated"),TEXT("BlueprintOverride method InitializeComponent"),TEXT("BlueprintOverride method UninitializeComponent"),TEXT("BlueprintOverride method OnComponentDestroyed")},true);}
struct FBindFixture_RuntimeComponentLifecycleTests_ComponentLifecycles_0 : ::AngelscriptBindTest::FBindTestFixtureBase
{
	using ComponentLifecycles = FBindFixture_RuntimeComponentLifecycleTests_ComponentLifecycles_0;

	void ComponentLifecycle()
	{

        FComponentLifecycleFixture Fixture;
        const FString ScriptSource=TEXT(R"AS(
			UCLASS()
			class ULifecycleTestComponent : UActorComponent
			{
				UPROPERTY()
				int LifecycleStage = 0;

				UPROPERTY()
				int TickCount = 0;

				UFUNCTION(BlueprintOverride)
				void BeginPlay()
				{
					LifecycleStage = 2;
				}

				UFUNCTION(BlueprintOverride)
				void Tick(float DeltaTime)
				{
					if (LifecycleStage == 2)
					{
						TickCount++;
					}
				}

				UFUNCTION(BlueprintOverride)
				void EndPlay(EEndPlayReason EndPlayReason)
				{
					if (LifecycleStage == 2)
					{
						LifecycleStage = 3;
					}
				}
			}

			UCLASS()
			class ACoverageComponentLifecycleActor : AActor
			{
				UPROPERTY(DefaultComponent)
				ULifecycleTestComponent TestComp;
			}
			)AS");
        const bool Started=Fixture.Load(ScriptSource,TEXT("ASCoverageComponentLifecycle.as"));
        if(!Started)TestRunner->AddError(Fixture.Error);
        UClass* ScriptClass=Started?Fixture.Runtime.FindScriptClass(TEXT("ACoverageComponentLifecycleActor")):nullptr;
		ASSERT_THAT(IsNotNull(ScriptClass, TEXT("Component lifecycle actor should compile")));
		if (ScriptClass == nullptr)
		{
			return;
		}

		AActor* Actor = Fixture.Spawn(ScriptClass);
		ASSERT_THAT(IsNotNull(Actor, TEXT("Component lifecycle actor should spawn")));
		if (Actor == nullptr)
		{
			return;
		}
		Fixture.BeginPlay();

		UActorComponent* TestComp = Actor->GetComponentByClass(UActorComponent::StaticClass());
		ASSERT_THAT(IsNotNull(TestComp, TEXT("TestComp should exist")));
		if (TestComp == nullptr)
		{
			return;
		}

		TestComp->PrimaryComponentTick.bCanEverTick = true;
		TestComp->SetComponentTickEnabled(true);
		ASSERT_THAT(IsTrue(VerifyByPath<FIntProperty, int32>(*TestRunner, TestComp, TEXT("LifecycleStage"), 2, TEXT("Lifecycle should reach BeginPlay stage"))));

		DispatchComponentTick( *TestComp, 0.1f, 2);

		int32 TickCount = 0;
		ASSERT_THAT(IsTrue(ReadIntByPath(*TestRunner, TestComp, TEXT("TickCount"), TickCount, TEXT("TickCount should be readable"))));
		ASSERT_THAT(AreEqual(2, TickCount, TEXT("Component Tick override should be dispatched exactly twice")));

		ASSERT_THAT(IsTrue(ExpectUnsupportedComponentTickSurface(
			*TestRunner,
			TEXT("ASCoverageComponentLifecycleUnsupportedTickSurface"))));
		ASSERT_THAT(IsTrue(ExpectUnsupportedNativeComponentCallbacks(
			*TestRunner,
			TEXT("ASCoverageComponentLifecycleUnsupportedNativeCallbacks"))));
	}
	void ComponentLifecycleOrdering()
	{

        FComponentLifecycleFixture Fixture;
        const FString ScriptSource=TEXT(R"AS(
			UCLASS()
			class UCoverageLifecycleOrderComponent : UActorComponent
			{
				UPROPERTY()
				int NextOrder = 0;

				UPROPERTY()
				int BeginPlayOrder = 0;

				UPROPERTY()
				int EndPlayOrder = 0;

				UPROPERTY()
				bool bSawOwnerDuringBeginPlay = false;

				int ClaimOrder()
				{
					NextOrder++;
					return NextOrder;
				}

				UFUNCTION(BlueprintOverride)
				void BeginPlay()
				{
					BeginPlayOrder = ClaimOrder();
					bSawOwnerDuringBeginPlay = GetOwner() != nullptr;
				}

				UFUNCTION(BlueprintOverride)
				void EndPlay(EEndPlayReason EndPlayReason)
				{
					EndPlayOrder = ClaimOrder();
				}
			}

			UCLASS()
			class ACoverageComponentLifecycleOrderingActor : AActor
			{
				UPROPERTY(DefaultComponent, RootComponent)
				USceneComponent Root;

				UPROPERTY(DefaultComponent)
				UCoverageLifecycleOrderComponent Probe;

				UPROPERTY()
				int ActorBeginPlayOrder = 0;

				UFUNCTION(BlueprintOverride)
				void BeginPlay()
				{
					ActorBeginPlayOrder = 1;
					Tags.Add(FName("ActorBeginPlayRan"));
				}
			}
			)AS");
        const bool Started=Fixture.Load(ScriptSource,TEXT("ASCoverageComponentLifecycleOrdering.as"));
        if(!Started)TestRunner->AddError(Fixture.Error);
        UClass* ScriptClass=Started?Fixture.Runtime.FindScriptClass(TEXT("ACoverageComponentLifecycleOrderingActor")):nullptr;
		ASSERT_THAT(IsNotNull(ScriptClass, TEXT("Component lifecycle ordering actor should compile")));
		if (ScriptClass == nullptr)
		{
			return;
		}

		FComponentLifecycleWorld World(Fixture);
		ASSERT_THAT(IsTrue(World.IsValid(), TEXT("Lifecycle ordering world should be valid")));
		if (!World.IsValid())
		{
			return;
		}
		AActor* Actor = World.SpawnActorOfClass(ScriptClass);
		ASSERT_THAT(IsNotNull(Actor, TEXT("Component lifecycle ordering actor should spawn")));
		if (Actor == nullptr)
		{
			return;
		}
		World.BeginPlay(*Actor);

		UObject* ProbeObject = nullptr;
		ASSERT_THAT(IsTrue(ReadObjectByPath(*TestRunner, Actor, TEXT("Probe"), ProbeObject, TEXT("Probe component should be readable"))));
		UActorComponent* Probe = Cast<UActorComponent>(ProbeObject);
		ASSERT_THAT(IsNotNull(Probe, TEXT("Probe should be an actor component")));
		if (Probe == nullptr)
		{
			return;
		}

		ASSERT_THAT(IsTrue(ExpectBoolByPath(*TestRunner, Probe, TEXT("bSawOwnerDuringBeginPlay"), true, TEXT("Component BeginPlay should observe its owner"))));
		ASSERT_THAT(IsTrue(Probe->IsRegistered(), TEXT("Default component should be registered before explicit unregister")));

		World.DestroyAndDrain(*Actor);

		int32 BeginPlayOrder = 0;
		int32 EndPlayOrder = 0;
		ASSERT_THAT(IsTrue(
			ReadIntByPath(*TestRunner, Probe, TEXT("BeginPlayOrder"), BeginPlayOrder, TEXT("BeginPlayOrder should be readable"))
			&& ReadIntByPath(*TestRunner, Probe, TEXT("EndPlayOrder"), EndPlayOrder, TEXT("EndPlayOrder should be readable")),
			TEXT("Lifecycle order values should be readable after DestroyAndDrain")));

		ASSERT_THAT(IsTrue(BeginPlayOrder > 0, TEXT("BeginPlay should be recorded")));
		ASSERT_THAT(IsTrue(EndPlayOrder > 0, TEXT("EndPlay should be recorded")));

		ASSERT_THAT(IsTrue(BeginPlayOrder < EndPlayOrder, TEXT("BeginPlay should precede EndPlay")));
	}

	void ComponentActorMultiAndDynamicLifecycleOrdering()
	{

        FComponentLifecycleFixture Fixture;
        const FString ScriptSource=TEXT(R"AS(
			UCLASS()
			class UCoverageRootLifecycleComponent : USceneComponent
			{
				UPROPERTY()
				int BeginPlayOrder = 0;

				UFUNCTION(BlueprintOverride)
				void BeginPlay()
				{
					AActor Owner = GetOwner();
					if (Owner != nullptr)
					{
						Owner.Tags.Add(FName("RootBeginPlay"));
						BeginPlayOrder = Owner.Tags.Num();
					}
				}
			}

			UCLASS()
			class UCoverageChildLifecycleComponent : USceneComponent
			{
				UPROPERTY()
				int BeginPlayOrder = 0;

				UFUNCTION(BlueprintOverride)
				void BeginPlay()
				{
					AActor Owner = GetOwner();
					if (Owner != nullptr)
					{
						Owner.Tags.Add(FName("ChildBeginPlay"));
						BeginPlayOrder = Owner.Tags.Num();
					}
				}
			}

			UCLASS()
			class UCoverageLaterLifecycleComponent : UActorComponent
			{
				UPROPERTY()
				int BeginPlayOrder = 0;

				UFUNCTION(BlueprintOverride)
				void BeginPlay()
				{
					AActor Owner = GetOwner();
					if (Owner != nullptr)
					{
						Owner.Tags.Add(FName("LaterBeginPlay"));
						BeginPlayOrder = Owner.Tags.Num();
					}
				}
			}

			UCLASS()
			class UCoverageDynamicLifecycleComponent : UActorComponent
			{
				UPROPERTY()
				int BeginPlayOrder = 0;

				UFUNCTION(BlueprintOverride)
				void BeginPlay()
				{
					AActor Owner = GetOwner();
					if (Owner != nullptr)
					{
						Owner.Tags.Add(FName("DynamicBeginPlay"));
						BeginPlayOrder = Owner.Tags.Num();
					}
				}
			}

			UCLASS()
			class ACoverageComponentMultiDynamicLifecycleActor : AActor
			{
				UPROPERTY(DefaultComponent, RootComponent)
				UCoverageRootLifecycleComponent Root;

				UPROPERTY(DefaultComponent, Attach=Root)
				UCoverageChildLifecycleComponent ChildProbe;

				UPROPERTY(DefaultComponent)
				UCoverageLaterLifecycleComponent LaterProbe;

				UPROPERTY()
				UCoverageDynamicLifecycleComponent DynamicProbe;

				UPROPERTY()
				int ActorBeginPlayOrder = 0;

				UPROPERTY()
				int RootBeginPlayOrder = 0;

				UPROPERTY()
				int ChildBeginPlayOrder = 0;

				UPROPERTY()
				int LaterBeginPlayOrder = 0;

				UPROPERTY()
				int DynamicBeginPlayOrder = 0;

				UPROPERTY()
				bool DynamicCreated = false;

				UFUNCTION(BlueprintOverride)
				void BeginPlay()
				{
					Tags.Add(FName("ActorBeginPlay"));
					ActorBeginPlayOrder = Tags.Num();
				}

				UFUNCTION()
				void CreateRuntimeProbe()
				{
					DynamicProbe = UCoverageDynamicLifecycleComponent::Create(this, FName("DynamicProbe"));
					if (DynamicProbe == nullptr)
					{
						return;
					}

					DynamicCreated = true;
					DynamicBeginPlayOrder = DynamicProbe.BeginPlayOrder;
				}

				UFUNCTION()
				void CaptureDefaultOrders()
				{
					RootBeginPlayOrder = Root.BeginPlayOrder;
					ChildBeginPlayOrder = ChildProbe.BeginPlayOrder;
					LaterBeginPlayOrder = LaterProbe.BeginPlayOrder;
				}
			}
			)AS");
        const bool Started=Fixture.Load(ScriptSource,TEXT("ASCoverageComponentMultiDynamicLifecycleOrdering.as"));
        if(!Started)TestRunner->AddError(Fixture.Error);
        UClass* ScriptClass=Started?Fixture.Runtime.FindScriptClass(TEXT("ACoverageComponentMultiDynamicLifecycleActor")):nullptr;
		ASSERT_THAT(IsNotNull(ScriptClass, TEXT("Component multi/dynamic lifecycle actor should compile")));
		if (ScriptClass == nullptr)
		{
			return;
		}

		AActor* Actor = Fixture.Spawn(ScriptClass);
		ASSERT_THAT(IsNotNull(Actor, TEXT("Component multi/dynamic lifecycle actor should spawn")));
		if (Actor == nullptr)
		{
			return;
		}
		Fixture.BeginPlay();

		FNativeVoidInvoker CaptureInvoker(*TestRunner, Actor, FName(TEXT("CaptureDefaultOrders")));
		ASSERT_THAT(IsTrue(CaptureInvoker.IsValid(), TEXT("CaptureDefaultOrders should be invokable")));
		ASSERT_THAT(IsTrue(CaptureInvoker.Call(), TEXT("CaptureDefaultOrders should execute")));

		int32 ActorBeginPlayOrder = 0;
		int32 RootBeginPlayOrder = 0;
		int32 ChildBeginPlayOrder = 0;
		int32 LaterBeginPlayOrder = 0;
		ASSERT_THAT(IsTrue(ReadIntByPath(*TestRunner, Actor, TEXT("ActorBeginPlayOrder"), ActorBeginPlayOrder, TEXT("ActorBeginPlayOrder should be readable"))));
		ASSERT_THAT(IsTrue(ReadIntByPath(*TestRunner, Actor, TEXT("RootBeginPlayOrder"), RootBeginPlayOrder, TEXT("RootBeginPlayOrder should be readable"))));
		ASSERT_THAT(IsTrue(ReadIntByPath(*TestRunner, Actor, TEXT("ChildBeginPlayOrder"), ChildBeginPlayOrder, TEXT("ChildBeginPlayOrder should be readable"))));
		ASSERT_THAT(IsTrue(ReadIntByPath(*TestRunner, Actor, TEXT("LaterBeginPlayOrder"), LaterBeginPlayOrder, TEXT("LaterBeginPlayOrder should be readable"))));
		ASSERT_THAT(IsTrue(ActorBeginPlayOrder > 0, TEXT("Actor BeginPlay should record an order")));
		ASSERT_THAT(IsTrue(RootBeginPlayOrder > 0, TEXT("Root component BeginPlay should record an order")));
		ASSERT_THAT(IsTrue(ChildBeginPlayOrder > 0, TEXT("Attached child component BeginPlay should record an order")));
		ASSERT_THAT(IsTrue(LaterBeginPlayOrder > 0, TEXT("Later default component BeginPlay should record an order")));
		ASSERT_THAT(IsTrue(RootBeginPlayOrder < ActorBeginPlayOrder, TEXT("Root default component BeginPlay should run before the AS actor BeginPlay body")));
		ASSERT_THAT(IsTrue(ChildBeginPlayOrder < ActorBeginPlayOrder, TEXT("Attached child default component BeginPlay should run before the AS actor BeginPlay body")));
		ASSERT_THAT(IsTrue(LaterBeginPlayOrder < ActorBeginPlayOrder, TEXT("Later default component BeginPlay should run before the AS actor BeginPlay body")));
		ASSERT_THAT(AreNotEqual(RootBeginPlayOrder, ChildBeginPlayOrder, TEXT("Root and child components should record distinct BeginPlay observations")));
		ASSERT_THAT(AreNotEqual(ChildBeginPlayOrder, LaterBeginPlayOrder, TEXT("Child and later components should record distinct BeginPlay observations")));

		FNativeVoidInvoker DynamicInvoker(*TestRunner, Actor, FName(TEXT("CreateRuntimeProbe")));
		ASSERT_THAT(IsTrue(DynamicInvoker.IsValid(), TEXT("CreateRuntimeProbe should be invokable")));
		ASSERT_THAT(IsTrue(DynamicInvoker.Call(), TEXT("CreateRuntimeProbe should execute")));

		int32 DynamicBeginPlayOrder = 0;
		ASSERT_THAT(IsTrue(ExpectBoolByPath(*TestRunner, Actor, TEXT("DynamicCreated"), true, TEXT("Runtime-created component should be created"))));
		ASSERT_THAT(IsTrue(ExpectComponentRegisteredByPath(*TestRunner, Actor, TEXT("DynamicProbe"), true, TEXT("Runtime-created component should register"))));
		ASSERT_THAT(IsTrue(ReadIntByPath(*TestRunner, Actor, TEXT("DynamicBeginPlayOrder"), DynamicBeginPlayOrder, TEXT("DynamicBeginPlayOrder should be readable"))));
		ASSERT_THAT(IsTrue(DynamicBeginPlayOrder > ActorBeginPlayOrder, TEXT("Runtime component BeginPlay should happen after actor BeginPlay")));
	}

	void CustomComponentLifecycleSuperCalls()
	{

        FComponentLifecycleFixture Fixture;
        const FString ScriptSource=TEXT(R"AS(
			UCLASS()
			class UCoverageBaseLifecycleSuperComponent : UActorComponent
			{
				UPROPERTY()
				int BaseBeginPlayCount = 0;

				UPROPERTY()
				int BaseTickCount = 0;

				UFUNCTION(BlueprintOverride)
				void BeginPlay()
				{
					BaseBeginPlayCount++;
				}

				UFUNCTION(BlueprintOverride)
				void Tick(float DeltaTime)
				{
					BaseTickCount++;
				}
			}

			UCLASS()
			class UCoverageDerivedLifecycleSuperComponent : UCoverageBaseLifecycleSuperComponent
			{
				UPROPERTY()
				int DerivedBeginPlayCount = 0;

				UPROPERTY()
				int DerivedTickCount = 0;

				UPROPERTY()
				int LastDeltaMillis = 0;

				UFUNCTION(BlueprintOverride)
				void BeginPlay()
				{
					Super::BeginPlay();
					DerivedBeginPlayCount++;
				}

				UFUNCTION(BlueprintOverride)
				void Tick(float DeltaTime)
				{
					Super::Tick(DeltaTime);
					DerivedTickCount++;
					LastDeltaMillis = int(DeltaTime * 1000.0f);
				}
			}

			UCLASS()
			class ACoverageComponentLifecycleSuperActor : AActor
			{
				UPROPERTY(DefaultComponent)
				UCoverageDerivedLifecycleSuperComponent SuperProbe;
			}
			)AS");
        const bool Started=Fixture.Load(ScriptSource,TEXT("ASCoverageComponentCustomLifecycleSuperCalls.as"));
        if(!Started)TestRunner->AddError(Fixture.Error);
        UClass* ScriptClass=Started?Fixture.Runtime.FindScriptClass(TEXT("ACoverageComponentLifecycleSuperActor")):nullptr;
		ASSERT_THAT(IsNotNull(ScriptClass, TEXT("Custom component lifecycle Super:: actor should compile")));
		if (ScriptClass == nullptr)
		{
			return;
		}

		AActor* Actor = Fixture.Spawn(ScriptClass);
		ASSERT_THAT(IsNotNull(Actor, TEXT("Custom component lifecycle Super:: actor should spawn")));
		if (Actor == nullptr)
		{
			return;
		}
		Fixture.BeginPlay();

		UObject* ProbeObject = nullptr;
		ASSERT_THAT(IsTrue(ReadObjectByPath(*TestRunner, Actor, TEXT("SuperProbe"), ProbeObject, TEXT("SuperProbe component should be readable"))));
		UActorComponent* Probe = Cast<UActorComponent>(ProbeObject);
		ASSERT_THAT(IsNotNull(Probe, TEXT("SuperProbe should be an actor component")));
		if (Probe == nullptr)
		{
			return;
		}

		Probe->PrimaryComponentTick.bCanEverTick = true;
		Probe->SetComponentTickEnabled(true);
		DispatchComponentTick( *Probe, 0.025f, 2);

		ASSERT_THAT(IsTrue(ExpectIntByPath(*TestRunner, Probe, TEXT("BaseBeginPlayCount"), 1, TEXT("Super::BeginPlay should execute the base component override once"))));
		ASSERT_THAT(IsTrue(ExpectIntByPath(*TestRunner, Probe, TEXT("DerivedBeginPlayCount"), 1, TEXT("Derived component BeginPlay override should execute once"))));
		ASSERT_THAT(IsTrue(ExpectIntByPath(*TestRunner, Probe, TEXT("BaseTickCount"), 2, TEXT("Super::Tick should execute the base component override for each dispatched tick"))));
		ASSERT_THAT(IsTrue(ExpectIntByPath(*TestRunner, Probe, TEXT("DerivedTickCount"), 2, TEXT("Derived component Tick override should execute for each dispatched tick"))));
		ASSERT_THAT(IsTrue(ExpectIntByPath(*TestRunner, Probe, TEXT("LastDeltaMillis"), 25, TEXT("Derived component Tick should receive DeltaTime after calling Super::Tick"))));
	}

	void ComponentTickControl()
	{

        FComponentLifecycleFixture Fixture;
        const FString ScriptSource=TEXT(R"AS(
			UCLASS()
			class UTickControlComponent : UActorComponent
			{
				UPROPERTY()
				int TickCount = 0;

				UPROPERTY()
				float AccumulatedTime = 0.0f;

				UFUNCTION(BlueprintOverride)
				void Tick(float DeltaTime)
				{
					TickCount++;
					AccumulatedTime += DeltaTime;
				}
			}

			UCLASS()
			class ACoverageComponentTickControlActor : AActor
			{
				UPROPERTY(DefaultComponent)
				UTickControlComponent TestComp;

				UPROPERTY()
				int DisableTickCount = 0;

				UFUNCTION(BlueprintOverride)
				void BeginPlay()
				{
					if (TestComp.IsComponentTickEnabled())
					{
						DisableTickCount = 1;
					}
				}

				UFUNCTION(BlueprintOverride)
				void Tick(float DeltaTime)
				{
					if (TestComp.TickCount >= 3 && DisableTickCount == 1)
					{
						TestComp.SetComponentTickEnabled(false);
						DisableTickCount = 2;
					}
				}
			}
			)AS");
        const bool Started=Fixture.Load(ScriptSource,TEXT("ASCoverageComponentTickControl.as"));
        if(!Started)TestRunner->AddError(Fixture.Error);
        UClass* ScriptClass=Started?Fixture.Runtime.FindScriptClass(TEXT("ACoverageComponentTickControlActor")):nullptr;
		ASSERT_THAT(IsNotNull(ScriptClass, TEXT("Component tick control actor should compile")));
		if (ScriptClass == nullptr)
		{
			return;
		}

		AActor* Actor = Fixture.Spawn(ScriptClass);
		ASSERT_THAT(IsNotNull(Actor, TEXT("Component tick control actor should spawn")));
		if (Actor == nullptr)
		{
			return;
		}

		UObject* ComponentObject = nullptr;
		ASSERT_THAT(IsTrue(ReadObjectByPath(*TestRunner, Actor, TEXT("TestComp"), ComponentObject, TEXT("TestComp should be readable"))));
		UActorComponent* Component = Cast<UActorComponent>(ComponentObject);
		ASSERT_THAT(IsNotNull(Component, TEXT("TestComp should be an actor component")));
		if (Component == nullptr)
		{
			return;
		}
		Component->PrimaryComponentTick.bCanEverTick = true;
		Component->SetComponentTickEnabled(true);
		Fixture.BeginPlay();

		for (int32 TickIndex = 0; TickIndex < 3; ++TickIndex)
		{
			DispatchComponentTick( *Component, 0.05f, 1);
			Fixture.TickWorld( 0.05f, 1);
		}

		ASSERT_THAT(IsTrue(VerifyByPath<FIntProperty, int32>(*TestRunner, Actor, TEXT("DisableTickCount"), 2, TEXT("Tick should be disabled after reaching count"))));
	}

	void ComponentTickConfigurationAndPrerequisites()
	{

        FComponentLifecycleFixture Fixture;
        const FString ScriptSource=TEXT(R"AS(
			UCLASS()
			class UCoverageTickConfigComponent : UActorComponent
			{
				UPROPERTY()
				int TickCount = 0;

				UFUNCTION(BlueprintOverride)
				void Tick(float DeltaTime)
				{
					TickCount++;
				}
			}

			UCLASS()
			class UCoverageTickDisabledComponent : UActorComponent
			{
			}

			UCLASS()
			class ACoverageComponentTickConfigurationActor : AActor
			{
				UPROPERTY(DefaultComponent)
				UCoverageTickConfigComponent TickComp;

				UPROPERTY(DefaultComponent)
				UCoverageTickDisabledComponent DisabledComp;

				UPROPERTY()
				bool StartTickEnabled = false;

				UPROPERTY()
				bool ComponentPrereqAdded = false;

				UPROPERTY()
				bool ActorPrereqAdded = false;

				UPROPERTY()
				bool ComponentPrereqRemoved = false;

				UFUNCTION(BlueprintOverride)
				void BeginPlay()
				{
					StartTickEnabled = TickComp.IsComponentTickEnabled();

					TickComp.AddTickPrerequisiteComponent(DisabledComp);
					ComponentPrereqAdded = true;

					TickComp.AddTickPrerequisiteActor(this);
					ActorPrereqAdded = true;

					TickComp.RemoveTickPrerequisiteComponent(DisabledComp);
					ComponentPrereqRemoved = true;
				}
			}
			)AS");
        const bool Started=Fixture.Load(ScriptSource,TEXT("ASCoverageComponentTickConfiguration.as"));
        if(!Started)TestRunner->AddError(Fixture.Error);
        UClass* ScriptClass=Started?Fixture.Runtime.FindScriptClass(TEXT("ACoverageComponentTickConfigurationActor")):nullptr;
		ASSERT_THAT(IsNotNull(ScriptClass, TEXT("Component tick configuration actor should compile")));
		if (ScriptClass == nullptr)
		{
			return;
		}

		AActor* Actor = Fixture.Spawn(ScriptClass);
		ASSERT_THAT(IsNotNull(Actor, TEXT("Component tick configuration actor should spawn")));
		if (Actor == nullptr)
		{
			return;
		}
		Fixture.BeginPlay();

		UObject* TickCompObject = nullptr;
		ASSERT_THAT(IsTrue(ReadObjectByPath(*TestRunner, Actor, TEXT("TickComp"), TickCompObject, TEXT("TickComp should be readable"))));
		UActorComponent* TickComp = Cast<UActorComponent>(TickCompObject);
		ASSERT_THAT(IsNotNull(TickComp, TEXT("TickComp should be an actor component")));
		if (TickComp == nullptr)
		{
			return;
		}
		TickComp->PrimaryComponentTick.bCanEverTick = true;
		TickComp->PrimaryComponentTick.TickInterval = 0.5f;
		TickComp->PrimaryComponentTick.TickGroup = ETickingGroup::TG_PrePhysics;
		TickComp->SetComponentTickEnabled(true);

		ASSERT_THAT(IsTrue(TickComp->PrimaryComponentTick.bCanEverTick, TEXT("C++ can enable bCanEverTick for script component tick dispatch")));
		ASSERT_THAT(IsTrue(TickComp->IsComponentTickEnabled(), TEXT("C++ can start component tick enabled")));
		ASSERT_THAT(IsTrue(FMath::IsNearlyEqual(TickComp->PrimaryComponentTick.TickInterval, 0.5f, 0.01f), TEXT("C++ can configure component tick interval")));
		ASSERT_THAT(AreEqual(ETickingGroup::TG_PrePhysics, TickComp->PrimaryComponentTick.TickGroup, TEXT("C++ can configure component tick group")));
		ASSERT_THAT(IsTrue(ExpectBoolByPath(*TestRunner, Actor, TEXT("StartTickEnabled"), true, TEXT("Script component tick override should start enabled when the component can tick"))));
		ASSERT_THAT(IsTrue(ExpectBoolByPath(*TestRunner, Actor, TEXT("ComponentPrereqAdded"), true, TEXT("AddTickPrerequisiteComponent should be callable"))));
		ASSERT_THAT(IsTrue(ExpectBoolByPath(*TestRunner, Actor, TEXT("ActorPrereqAdded"), true, TEXT("AddTickPrerequisiteActor should be callable"))));
		ASSERT_THAT(IsTrue(ExpectBoolByPath(*TestRunner, Actor, TEXT("ComponentPrereqRemoved"), true, TEXT("RemoveTickPrerequisiteComponent should be callable"))));
	}

};

TEST_CASE("AngelscriptBind.Game.ComponentLifecycles.ComponentLifecycle", "[Game][ComponentLifecycles]")
{
	FBindFixture_RuntimeComponentLifecycleTests_ComponentLifecycles_0 FixtureInstance;
	FixtureInstance.ComponentLifecycle();
}
TEST_CASE("AngelscriptBind.Game.ComponentLifecycles.ComponentLifecycleOrdering", "[Game][ComponentLifecycles]")
{
	FBindFixture_RuntimeComponentLifecycleTests_ComponentLifecycles_0 FixtureInstance;
	FixtureInstance.ComponentLifecycleOrdering();
}
TEST_CASE("AngelscriptBind.Game.ComponentLifecycles.ComponentActorMultiAndDynamicLifecycleOrdering", "[Game][ComponentLifecycles]")
{
	FBindFixture_RuntimeComponentLifecycleTests_ComponentLifecycles_0 FixtureInstance;
	FixtureInstance.ComponentActorMultiAndDynamicLifecycleOrdering();
}
TEST_CASE("AngelscriptBind.Game.ComponentLifecycles.CustomComponentLifecycleSuperCalls", "[Game][ComponentLifecycles]")
{
	FBindFixture_RuntimeComponentLifecycleTests_ComponentLifecycles_0 FixtureInstance;
	FixtureInstance.CustomComponentLifecycleSuperCalls();
}
TEST_CASE("AngelscriptBind.Game.ComponentLifecycles.ComponentTickControl", "[Game][ComponentLifecycles]")
{
	FBindFixture_RuntimeComponentLifecycleTests_ComponentLifecycles_0 FixtureInstance;
	FixtureInstance.ComponentTickControl();
}
TEST_CASE("AngelscriptBind.Game.ComponentLifecycles.ComponentTickConfigurationAndPrerequisites", "[Game][ComponentLifecycles]")
{
	FBindFixture_RuntimeComponentLifecycleTests_ComponentLifecycles_0 FixtureInstance;
	FixtureInstance.ComponentTickConfigurationAndPrerequisites();
}

}
#endif
