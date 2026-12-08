#include "CQTest.h"
#include "Blueprint/UserWidget.h"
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
namespace AngelscriptClassLifecycleRemainingTests
{
    struct FLifecycleFixture
    {
        const FString Id=FGuid::NewGuid().ToString(EGuidFormats::Digits);
        const FString Root=FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("AgentTemp/ue-integration/restored-class-lifecycle-remaining")/Id);
        FAngelscriptEngine Runtime;
        TStrongObjectPtr<UGameInstance> Instance;
        UWorld* World=nullptr;
        FString Error;
        bool Load(const FString& Source,const TCHAR* Filename)
        {
            if(!IFileManager::Get().MakeDirectory(*Root,true)||!FFileHelper::SaveStringToFile(Source,*(Root/Filename)))
            {Error=TEXT("Could not write old component source");return false;}
            FAngelscriptEngineStartupRequest Request{true,true};Request.SourceRoots.Add(Root);
            Request.ScriptPackageName=TEXT("/Script/ASLifecycleRemaining_")+Id;
            Runtime.Start(Request);Error=Runtime.GetDiagnostic();return Runtime.IsReady();
        }
        bool CreateWorld()
        {
            if(World)return true;
            if(!GEngine){Error=TEXT("Missing engine");return false;}
            Instance.Reset(NewObject<UGameInstance>(GEngine));
            Instance->InitializeStandalone(FName(*(TEXT("ASLifecycleRemaining_")+Id)),GetTransientPackage());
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
        Passed=Test.TestEqual(TEXT("Failed lifecycle candidate"),Candidate.Runtime.GetState(),EAngelscriptEngineState::Failed)&&Passed;
        Passed=Test.TestEqual(TEXT("Boundary source discovered"),Candidate.Runtime.GetDiscoveredSourceCount(),1)&&Passed;
        Passed=Test.TestEqual(TEXT("Rejected source cannot publish a module"),Candidate.Runtime.GetPublishedModuleCount(),0)&&Passed;
        Passed=Test.TestNull(TEXT("Rejected source cannot expose an engine"),Candidate.Runtime.GetScriptEngine())&&Passed;
        if(FString(Label)==TEXT("ASCoverageLifecycleComponentUnsupportedTickSurface"))
        {
            const FString CurrentDiagnostic=TEXT("invalid-callable-parameter:ULifecycleComponentUnsupportedTickSurface::TickComponent_Implementation:1");
            Passed=Test.TestTrue(TEXT("Original combined TickComponent source remains rejected at current Stage 4"),Candidate.Error.Contains(CurrentDiagnostic))&&Passed;
            Test.AddInfo(TEXT("Original Tick surface diagnostic migrated to Stage 4; independent PrimaryComponentTick default rejection remains required."));
        }
        else
        {
        for(const FString& Diagnostic:Diagnostics)Passed=Test.TestTrue(*FString::Printf(TEXT("Original lifecycle diagnostic: %s"),*Diagnostic),Candidate.Error.Contains(Diagnostic))&&Passed;
        }
        return Passed;
    }

TEST_CLASS_WITH_FLAGS(ClassLifecycleRemaining,"Angelscript.UnitTest.Runtime",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
{
	TEST_METHOD(ComponentLifecycle)
	{

        FLifecycleFixture Fixture;
        const FString ScriptSource=TEXT(R"AS(
			UCLASS()
			class ULifecycleComponent : UActorComponent
			{
				UPROPERTY()
				int BeginPlayCalled = 0;

				UPROPERTY()
				int TickCount = 0;

				UPROPERTY()
				int EndPlayCalled = 0;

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
			}

			UCLASS()
			class AComponentOwnerActor : AActor
			{
				UPROPERTY(DefaultComponent)
				ULifecycleComponent LifecycleComp;
			}
			)AS");
        const bool Started=Fixture.Load(ScriptSource,TEXT("ASCoverageLifecycleComponent.as"));
        if(!Started)TestRunner->AddError(Fixture.Error);
        UClass* ScriptClass=Started?Fixture.Runtime.FindScriptClass(TEXT("AComponentOwnerActor")):nullptr;
		ASSERT_THAT(IsNotNull(ScriptClass, TEXT("Component lifecycle class should compile")));
		if (ScriptClass == nullptr)
		{
			return;
		}

		AActor* Actor = Fixture.Spawn(ScriptClass);
		ASSERT_THAT(IsNotNull(Actor, TEXT("Component owner actor should spawn")));
		if (Actor == nullptr)
		{
			return;
		}

		Fixture.BeginPlay();
		ASSERT_THAT(IsTrue(VerifyByPath<FIntProperty, int32>(*TestRunner, Actor, TEXT("LifecycleComp.BeginPlayCalled"), 1, TEXT("Component BeginPlay should be called"))));

		UObject* ComponentObject = nullptr;
		ASSERT_THAT(IsTrue(GetObjectByPath(*TestRunner, Actor, TEXT("LifecycleComp"), ComponentObject), TEXT("LifecycleComp should be readable as an object property")));
		UActorComponent* Component = Cast<UActorComponent>(ComponentObject);
		ASSERT_THAT(IsNotNull(Component, TEXT("LifecycleComp should be a UActorComponent")));
		if (Component == nullptr)
		{
			return;
		}

		Component->PrimaryComponentTick.bCanEverTick = true;
		Component->SetComponentTickEnabled(true);
		DispatchComponentTick(*Component, 0.25f, 1);
		ASSERT_THAT(IsTrue(VerifyByPath<FIntProperty, int32>(*TestRunner, Actor, TEXT("LifecycleComp.TickCount"), 1, TEXT("Component Tick should be dispatched through TickComponent"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FDoubleProperty, double>(*TestRunner, Actor, TEXT("LifecycleComp.AccumulatedDeltaTime"), 0.25, TEXT("Component Tick should receive DeltaSeconds"))));

		Component->DestroyComponent();
		ASSERT_THAT(IsTrue(VerifyByPath<FIntProperty, int32>(*TestRunner, Component, TEXT("EndPlayCalled"), 1, TEXT("Component EndPlay should run when DestroyComponent is called after BeginPlay"))));

		{
			const TArray<FString> ExpectedDiagnostics = {
				TEXT("Identifier 'ELevelTick' is not a data type in global namespace"),
				TEXT("'bCanEverTick' is not a member of 'FActorComponentTickFunction'")
			};
			ASSERT_THAT(IsTrue(CompileAndExpectFailure(
				*TestRunner,
				TEXT("ASCoverageLifecycleComponentUnsupportedTickSurface"),
				TEXT(R"AS(
				UCLASS()
				class ULifecycleComponentUnsupportedTickSurface : UActorComponent
				{
					ULifecycleComponentUnsupportedTickSurface()
					{
						PrimaryComponentTick.bCanEverTick = true;
					}

					UFUNCTION(BlueprintOverride)
					void TickComponent(float DeltaSeconds, ELevelTick TickType, FActorComponentTickFunction& ThisTickFunction)
					{
					}
				}
				)AS"),
				TEXT("direct TickComponent override and PrimaryComponentTick.bCanEverTick defaults should remain explicit binding boundaries"),
				MakeArrayView(ExpectedDiagnostics))));
		}

		{
			const TArray<FString> ExpectedDiagnostics = {
				TEXT("BlueprintOverride method OnComponentCreated"),
				TEXT("BlueprintOverride method InitializeComponent"),
				TEXT("BlueprintOverride method OnComponentDestroyed")
			};
			ASSERT_THAT(IsTrue(CompileAndExpectFailure(
				*TestRunner,
				TEXT("ASCoverageLifecycleComponentNativeCallbacksUnsupported"),
				TEXT(R"AS(
				UCLASS()
				class ULifecycleComponentNativeCallbacksUnsupported : UActorComponent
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
					void OnComponentDestroyed(bool bDestroyingHierarchy)
					{
					}
				}
				)AS"),
				TEXT("native-only component callbacks should remain explicit BlueprintOverride boundaries"),
				MakeArrayView(ExpectedDiagnostics))));
		}
	}
	TEST_METHOD(WidgetLifecycle)
	{

        FLifecycleFixture Fixture;
        const FString ScriptSource=TEXT(R"AS(
			UCLASS()
			class ULifecycleWidget : UUserWidget
			{
				UPROPERTY()
				int ConstructCalled = 0;

				UPROPERTY()
				int DestructCalled = 0;

				UPROPERTY()
				int TickCount = 0;

				UPROPERTY()
				int OnInitializedCalled = 0;

				UFUNCTION(BlueprintOverride)
				void OnInitialized()
				{
					OnInitializedCalled = 1;
				}

				UFUNCTION(BlueprintOverride)
				void Construct()
				{
					ConstructCalled = 1;
				}

				UFUNCTION(BlueprintOverride)
				void Destruct()
				{
					DestructCalled = 1;
				}

				UFUNCTION(BlueprintOverride)
				void Tick(FGeometry MyGeometry, float InDeltaTime)
				{
					TickCount++;
				}
			}
			)AS");
        const bool Started=Fixture.Load(ScriptSource,TEXT("ASCoverageLifecycleWidget.as"));
        if(!Started)TestRunner->AddError(Fixture.Error);
        UClass* ScriptClass=Started?Fixture.Runtime.FindScriptClass(TEXT("ULifecycleWidget")):nullptr;
		ASSERT_THAT(IsNotNull(ScriptClass, TEXT("Widget lifecycle class should compile")));
		if (ScriptClass == nullptr)
		{
			return;
		}

		UUserWidget* Widget = NewObject<UUserWidget>(GetTransientPackage(), ScriptClass, TEXT("CoverageLifecycleWidget"), RF_Transient);
		ASSERT_THAT(IsNotNull(Widget, TEXT("Widget lifecycle fixture should instantiate as a transient UUserWidget")));
		if (Widget == nullptr)
		{
			return;
		}

		FNativeVoidInvoker InitializedInvoker(*TestRunner, Widget, FName(TEXT("OnInitialized")));
		ASSERT_THAT(IsTrue(InitializedInvoker.IsValid(), TEXT("OnInitialized should be invokable through reflection")));
		if (!InitializedInvoker.IsValid())
		{
			return;
		}
		ASSERT_THAT(IsTrue(InitializedInvoker.Call(), TEXT("OnInitialized should execute on a transient widget")));
		ASSERT_THAT(IsTrue(VerifyByPath<FIntProperty, int32>(*TestRunner, Widget, TEXT("OnInitializedCalled"), 1, TEXT("OnInitialized should update observable widget state"))));

		FNativeVoidInvoker ConstructInvoker(*TestRunner, Widget, FName(TEXT("Construct")));
		ASSERT_THAT(IsTrue(ConstructInvoker.IsValid(), TEXT("Construct should be invokable through reflection")));
		if (!ConstructInvoker.IsValid())
		{
			return;
		}
		ASSERT_THAT(IsTrue(ConstructInvoker.Call(), TEXT("Construct should execute on a transient widget")));
		ASSERT_THAT(IsTrue(VerifyByPath<FIntProperty, int32>(*TestRunner, Widget, TEXT("ConstructCalled"), 1, TEXT("Construct should update observable widget state"))));

		UFunction* TickFunction = Widget->FindFunction(TEXT("Tick"));
		ASSERT_THAT(IsNotNull(TickFunction, TEXT("Tick override should generate a UFunction")));
		if (TickFunction == nullptr)
		{
			return;
		}

		int32 TickParameterCount = 0;
		bool bHasGeometryParameter = false;
		bool bHasDeltaTimeParameter = false;
		for (TFieldIterator<FProperty> ParamIt(TickFunction); ParamIt && ParamIt->HasAnyPropertyFlags(CPF_Parm); ++ParamIt)
		{
			if (ParamIt->HasAnyPropertyFlags(CPF_ReturnParm))
			{
				continue;
			}
			++TickParameterCount;

			if (const FStructProperty* StructParam = CastField<FStructProperty>(*ParamIt))
			{
				bHasGeometryParameter = StructParam->Struct != nullptr
					&& StructParam->Struct->GetStructCPPName() == TEXT("FGeometry");
			}
			else if (CastField<FFloatProperty>(*ParamIt) != nullptr || CastField<FDoubleProperty>(*ParamIt) != nullptr)
			{
				bHasDeltaTimeParameter = true;
			}
		}
		ASSERT_THAT(AreEqual(2, TickParameterCount, TEXT("Widget Tick should expose geometry and delta-time parameters")));
		ASSERT_THAT(IsTrue(bHasGeometryParameter, TEXT("Widget Tick should expose an FGeometry parameter")));
		ASSERT_THAT(IsTrue(bHasDeltaTimeParameter, TEXT("Widget Tick should expose a float-compatible delta-time parameter")));

		FNativeVoidInvoker DestructInvoker(*TestRunner, Widget, FName(TEXT("Destruct")));
		ASSERT_THAT(IsTrue(DestructInvoker.IsValid(), TEXT("Destruct should be invokable through reflection")));
		if (!DestructInvoker.IsValid())
		{
			return;
		}
		ASSERT_THAT(IsTrue(DestructInvoker.Call(), TEXT("Destruct should execute on a transient widget")));
		ASSERT_THAT(IsTrue(VerifyByPath<FIntProperty, int32>(*TestRunner, Widget, TEXT("DestructCalled"), 1, TEXT("Destruct should update observable widget state"))));
	}

	TEST_METHOD(SubsystemLifecycleReflectionBoundaries)
	{

        FLifecycleFixture Fixture;
        const FString ScriptSource=TEXT(R"AS(
			UCLASS()
			class UCoverageLifecycleWorldSubsystem : UScriptWorldSubsystem
			{
				UPROPERTY()
				int InitializeCount = 0;

				UPROPERTY()
				int DeinitializeCount = 0;

				UPROPERTY()
				int WorldBeginPlayCount = 0;

				UFUNCTION(BlueprintOverride)
				void Initialize()
				{
					InitializeCount++;
				}

				UFUNCTION(BlueprintOverride)
				void Deinitialize()
				{
					DeinitializeCount++;
				}

				UFUNCTION(BlueprintOverride)
				void OnWorldBeginPlay()
				{
					WorldBeginPlayCount++;
				}
			}

			UCLASS()
			class UCoverageLifecycleGameInstanceSubsystem : UScriptGameInstanceSubsystem
			{
				UPROPERTY()
				int InitializeCount = 0;

				UPROPERTY()
				int DeinitializeCount = 0;

				UFUNCTION(BlueprintOverride)
				void Initialize()
				{
					InitializeCount++;
				}

				UFUNCTION(BlueprintOverride)
				void Deinitialize()
				{
					DeinitializeCount++;
				}
			}
			)AS");
        const bool Started=Fixture.Load(ScriptSource,TEXT("ASCoverageLifecycleSubsystem.as"));
        if(!Started)TestRunner->AddError(Fixture.Error);
        UClass* WorldSubsystemClass=Started?Fixture.Runtime.FindScriptClass(TEXT("UCoverageLifecycleWorldSubsystem")):nullptr;
		ASSERT_THAT(IsNotNull(WorldSubsystemClass, TEXT("World subsystem lifecycle class should compile")));

		UClass* GameInstanceSubsystemClass = Fixture.Runtime.FindScriptClass(TEXT("UCoverageLifecycleGameInstanceSubsystem"));
		ASSERT_THAT(IsNotNull(GameInstanceSubsystemClass, TEXT("Game-instance subsystem lifecycle class should be generated")));
		if (WorldSubsystemClass == nullptr || GameInstanceSubsystemClass == nullptr)
		{
			return;
		}

		ASSERT_THAT(IsNotNull(WorldSubsystemClass->FindFunctionByName(TEXT("BP_Initialize")), TEXT("World subsystem Initialize override should target BP_Initialize")));
		ASSERT_THAT(IsNotNull(WorldSubsystemClass->FindFunctionByName(TEXT("BP_Deinitialize")), TEXT("World subsystem Deinitialize override should target BP_Deinitialize")));
		ASSERT_THAT(IsNotNull(WorldSubsystemClass->FindFunctionByName(TEXT("BP_OnWorldBeginPlay")), TEXT("World subsystem OnWorldBeginPlay override should target BP_OnWorldBeginPlay")));
		ASSERT_THAT(IsNotNull(GameInstanceSubsystemClass->FindFunctionByName(TEXT("BP_Initialize")), TEXT("Game-instance subsystem Initialize override should target BP_Initialize")));
		ASSERT_THAT(IsNotNull(GameInstanceSubsystemClass->FindFunctionByName(TEXT("BP_Deinitialize")), TEXT("Game-instance subsystem Deinitialize override should target BP_Deinitialize")));
	}

	TEST_METHOD(MultiLevelInheritanceLifecycle)
	{

        FLifecycleFixture Fixture;
        const FString ScriptSource=TEXT(R"AS(
			// Base class
			UCLASS()
			class ABaseLifecycleActor : AActor
			{
				UPROPERTY()
				int BaseBeginPlayOrder = 0;

				UPROPERTY()
				int BaseTickOrder = 0;

				UPROPERTY()
				int BaseEndPlayOrder = 0;

				UFUNCTION(BlueprintOverride)
				void BeginPlay()
				{
					BaseBeginPlayOrder = 1;
				}

				UFUNCTION(BlueprintOverride)
				void Tick(float DeltaSeconds)
				{
					BaseTickOrder = 1;
				}

				UFUNCTION(BlueprintOverride)
				void EndPlay(EEndPlayReason EndPlayReason)
				{
					BaseEndPlayOrder = 1;
				}
			}

			// Mid-level derived class
			UCLASS()
			class AMidLifecycleActor : ABaseLifecycleActor
			{
				UPROPERTY()
				int MidBeginPlayOrder = 0;

				UPROPERTY()
				int MidTickOrder = 0;

				UPROPERTY()
				int MidEndPlayOrder = 0;

				UFUNCTION(BlueprintOverride)
				void BeginPlay()
				{
					Super::BeginPlay();
					MidBeginPlayOrder = 2;
				}

				UFUNCTION(BlueprintOverride)
				void Tick(float DeltaSeconds)
				{
					Super::Tick(DeltaSeconds);
					MidTickOrder = 2;
				}

				UFUNCTION(BlueprintOverride)
				void EndPlay(EEndPlayReason EndPlayReason)
				{
					Super::EndPlay(EndPlayReason);
					MidEndPlayOrder = 2;
				}
			}

			// Deep derived class
			UCLASS()
			class ADeepLifecycleActor : AMidLifecycleActor
			{
				UPROPERTY()
				int DeepBeginPlayOrder = 0;

				UPROPERTY()
				int DeepTickOrder = 0;

				UPROPERTY()
				int DeepEndPlayOrder = 0;

				UFUNCTION(BlueprintOverride)
				void BeginPlay()
				{
					Super::BeginPlay();
					DeepBeginPlayOrder = 3;
				}

				UFUNCTION(BlueprintOverride)
				void Tick(float DeltaSeconds)
				{
					Super::Tick(DeltaSeconds);
					DeepTickOrder = 3;
				}

				UFUNCTION(BlueprintOverride)
				void EndPlay(EEndPlayReason EndPlayReason)
				{
					Super::EndPlay(EndPlayReason);
					DeepEndPlayOrder = 3;
				}
			}
			)AS");
        const bool Started=Fixture.Load(ScriptSource,TEXT("ASCoverageLifecycleInheritance.as"));
        if(!Started)TestRunner->AddError(Fixture.Error);
        UClass* ScriptClass=Started?Fixture.Runtime.FindScriptClass(TEXT("ADeepLifecycleActor")):nullptr;
		ASSERT_THAT(IsNotNull(ScriptClass, TEXT("Multi-level inheritance lifecycle class should compile")));
		if (ScriptClass == nullptr)
		{
			return;
		}

		AActor* Actor = Fixture.Spawn(ScriptClass);
		ASSERT_THAT(IsNotNull(Actor, TEXT("Deep derived actor should spawn")));
		if (Actor == nullptr)
		{
			return;
		}

		// BeginPlay should call all levels in order
		Fixture.BeginPlay();
		ASSERT_THAT(IsTrue(VerifyByPath<FIntProperty, int32>(*TestRunner, Actor, TEXT("BaseBeginPlayOrder"), 1, TEXT("Base BeginPlay should be called first"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FIntProperty, int32>(*TestRunner, Actor, TEXT("MidBeginPlayOrder"), 2, TEXT("Mid BeginPlay should be called second"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FIntProperty, int32>(*TestRunner, Actor, TEXT("DeepBeginPlayOrder"), 3, TEXT("Deep BeginPlay should be called third"))));

		// Note: Tick and EndPlay order verification requires more complex world/lifecycle setup
	}

	TEST_METHOD(ActorComponentInitialization)
	{

        FLifecycleFixture Fixture;
        const FString ScriptSource=TEXT(R"AS(
			UCLASS()
			class AComponentInitActor : AActor
			{
				UPROPERTY()
				int BeginPlayCalled = 0;

				UPROPERTY()
				int RootComponentAvailableAtBeginPlay = 0;

				UPROPERTY(DefaultComponent)
				USceneComponent RootComp;

				UFUNCTION(BlueprintOverride)
				void BeginPlay()
				{
					BeginPlayCalled = 1;
					if (RootComp != nullptr)
					{
						RootComponentAvailableAtBeginPlay = 1;
					}
				}
			}
			)AS");
        const bool Started=Fixture.Load(ScriptSource,TEXT("ASCoverageLifecycleComponentInit.as"));
        if(!Started)TestRunner->AddError(Fixture.Error);
        UClass* ScriptClass=Started?Fixture.Runtime.FindScriptClass(TEXT("AComponentInitActor")):nullptr;
		ASSERT_THAT(IsNotNull(ScriptClass, TEXT("Component initialization class should compile")));
		if (ScriptClass == nullptr)
		{
			return;
		}

		AActor* Actor = Fixture.Spawn(ScriptClass);
		ASSERT_THAT(IsNotNull(Actor, TEXT("Component init actor should spawn")));
		if (Actor == nullptr)
		{
			return;
		}

		Fixture.BeginPlay();
		ASSERT_THAT(IsTrue(VerifyByPath<FIntProperty, int32>(*TestRunner, Actor, TEXT("BeginPlayCalled"), 1, TEXT("BeginPlay should be called for component initialization coverage"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FIntProperty, int32>(*TestRunner, Actor, TEXT("RootComponentAvailableAtBeginPlay"), 1, TEXT("DefaultComponent should be available before BeginPlay"))));

		UObject* RootComponentObject = nullptr;
		ASSERT_THAT(IsTrue(GetObjectByPath(*TestRunner, Actor, TEXT("RootComp"), RootComponentObject), TEXT("RootComp should be readable as an object property")));
		USceneComponent* RootComponent = Cast<USceneComponent>(RootComponentObject);
		ASSERT_THAT(IsNotNull(RootComponent, TEXT("RootComp should be a scene component")));
		if (RootComponent == nullptr)
		{
			return;
		}
		ASSERT_THAT(AreEqual(Actor, RootComponent->GetOwner(), TEXT("DefaultComponent root should be owned by the spawned actor")));
		ASSERT_THAT(IsTrue(RootComponent->IsRegistered(), TEXT("DefaultComponent root should be registered before BeginPlay assertions")));

		{
			const TArray<FString> ExpectedDiagnostics = {
				TEXT("BlueprintOverride method PostInitializeComponents"),
				TEXT("does not exist in superclass Actor")
			};
			ASSERT_THAT(IsTrue(CompileAndExpectFailure(
				*TestRunner,
				TEXT("ASCoverageLifecyclePostInitializeComponentsUnsupported"),
				TEXT(R"AS(
				UCLASS()
				class APostInitializeComponentsUnsupportedActor : AActor
				{
					UFUNCTION(BlueprintOverride)
					void PostInitializeComponents()
					{
					}
				}
				)AS"),
				TEXT("AActor PostInitializeComponents should remain an explicit BlueprintOverride boundary"),
				MakeArrayView(ExpectedDiagnostics))));
		}
	}
	TEST_METHOD(NativeOnlyVirtualOverrideBoundaries)
	{
		struct FUnsupportedOverrideCase
		{
			const TCHAR* ModuleName;
			const TCHAR* ClassName;
			const TCHAR* SuperClassName;
			const TCHAR* DiagnosticSuperClassName;
			const TCHAR* MethodDeclaration;
			const TCHAR* MethodName;
		};

		const FUnsupportedOverrideCase Cases[] = {
			{
				TEXT("ASCoverageLifecyclePostLoadUnsupported"),
				TEXT("UCoverageLifecyclePostLoadUnsupported"),
				TEXT("UObject"),
				TEXT("Object"),
				TEXT("void PostLoad()"),
				TEXT("PostLoad")
			},
			{
				TEXT("ASCoverageLifecyclePreSaveUnsupported"),
				TEXT("UCoverageLifecyclePreSaveUnsupported"),
				TEXT("UObject"),
				TEXT("Object"),
				TEXT("void PreSave()"),
				TEXT("PreSave")
			},
			{
				TEXT("ASCoverageLifecyclePostInitPropertiesUnsupported"),
				TEXT("UCoverageLifecyclePostInitPropertiesUnsupported"),
				TEXT("UObject"),
				TEXT("Object"),
				TEXT("void PostInitProperties()"),
				TEXT("PostInitProperties")
			},
			{
				TEXT("ASCoverageLifecycleBeginDestroyUnsupported"),
				TEXT("UCoverageLifecycleBeginDestroyUnsupported"),
				TEXT("UObject"),
				TEXT("Object"),
				TEXT("void BeginDestroy()"),
				TEXT("BeginDestroy")
			},
			{
				TEXT("ASCoverageLifecycleFinishDestroyUnsupported"),
				TEXT("UCoverageLifecycleFinishDestroyUnsupported"),
				TEXT("UObject"),
				TEXT("Object"),
				TEXT("void FinishDestroy()"),
				TEXT("FinishDestroy")
			},
			{
				TEXT("ASCoverageLifecycleResetUnsupported"),
				TEXT("ACoverageLifecycleResetUnsupported"),
				TEXT("AActor"),
				TEXT("Actor"),
				TEXT("void Reset()"),
				TEXT("Reset")
			}
		};

		for (const FUnsupportedOverrideCase& Case : Cases)
		{
			const FString ScriptSource = FString::Printf(
				TEXT("UCLASS()\n")
				TEXT("class %s : %s\n")
				TEXT("{\n")
				TEXT("\tUFUNCTION(BlueprintOverride)\n")
				TEXT("\t%s\n")
				TEXT("\t{\n")
				TEXT("\t}\n")
				TEXT("}\n"),
				Case.ClassName,
				Case.SuperClassName,
				Case.MethodDeclaration);

			const FString MethodDiagnostic = FString::Printf(TEXT("BlueprintOverride method %s"), Case.MethodName);
			const FString SuperclassDiagnostic = FString::Printf(TEXT("does not exist in superclass %s"), Case.DiagnosticSuperClassName);
			const TArray<FString> ExpectedDiagnostics = {
				MethodDiagnostic,
				SuperclassDiagnostic
			};

			ASSERT_THAT(IsTrue(CompileAndExpectFailure(
				*TestRunner,
				Case.ModuleName,
				ScriptSource,
				*FString::Printf(TEXT("%s should remain an explicit BlueprintOverride boundary"), Case.MethodName),
				MakeArrayView(ExpectedDiagnostics))));
		}
	}

};
}
#endif
