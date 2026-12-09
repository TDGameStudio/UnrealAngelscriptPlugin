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
namespace AngelscriptComponentOperationTests
{
    struct FComponentOperationFixture
    {
        const FString Id=FGuid::NewGuid().ToString(EGuidFormats::Digits);
        const FString Root=FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("AgentTemp/ue-integration/restored-component-operations")/Id);
        FAngelscriptEngine Runtime;
        TStrongObjectPtr<UGameInstance> Instance;
        UWorld* World=nullptr;
        FString Error;
        bool Load(const FString& Source,const TCHAR* Filename)
        {
            if(!IFileManager::Get().MakeDirectory(*Root,true)||!FFileHelper::SaveStringToFile(Source,*(Root/Filename)))
            {Error=TEXT("Could not write old component source");return false;}
            FAngelscriptEngineStartupRequest Request{true,true};Request.SourceRoots.Add(Root);
            Request.ScriptPackageName=TEXT("/Script/ASComponentOperations_")+Id;
            Runtime.Start(Request);Error=Runtime.GetDiagnostic();return Runtime.IsReady();
        }
        bool CreateWorld()
        {
            if(World)return true;
            if(!GEngine){Error=TEXT("Missing engine");return false;}
            Instance.Reset(NewObject<UGameInstance>(GEngine));
            AngelscriptBindTests::InitializeHeadlessStandalone(Instance, FName(*(TEXT("ASComponentOperations_")+Id)),GetTransientPackage());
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
        ~FComponentOperationFixture()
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
    struct FComponentOperationWorld
    {
        FComponentOperationFixture& Fixture;
        explicit FComponentOperationWorld(FComponentOperationFixture& In):Fixture(In){}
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
        FComponentOperationFixture Candidate;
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
    bool ExpectUnsupportedActorComponentRegistrationSurface(FAutomationTestBase& Test,const TCHAR* ModuleName)
    {return RejectOriginalSource(Test,ModuleName,TEXT(R"AS(
			UCLASS()
			class UCoverageUnsupportedRegistrationProbe : UActorComponent
			{
			}

			UCLASS()
			class ACoverageUnsupportedComponentRegistrationSurface : AActor
			{
				UPROPERTY(DefaultComponent)
				UCoverageUnsupportedRegistrationProbe Probe;

				UFUNCTION(BlueprintOverride)
				void BeginPlay()
				{
					bool bRegistered = Probe.IsRegistered();
					Probe.UnregisterComponent();
					Probe.RegisterComponent();
				}
			}
			)AS"),{TEXT("unresolved-member-call:IsRegistered"),TEXT("unresolved-member-call:RegisterComponent"),TEXT("unresolved-member-call:UnregisterComponent")},false);}
    bool ExpectUnsupportedFindComponentByClassSurface(FAutomationTestBase& Test,const TCHAR* ModuleName)
    {return RejectOriginalSource(Test,ModuleName,TEXT(R"AS(
			UCLASS()
			class UCoverageUnsupportedFindComponentProbe : UActorComponent
			{
			}

			UCLASS()
			class ACoverageUnsupportedFindComponentByClassActor : AActor
			{
				UPROPERTY(DefaultComponent)
				UCoverageUnsupportedFindComponentProbe Probe;

				UFUNCTION(BlueprintOverride)
				void BeginPlay()
				{
					UActorComponent Found = FindComponentByClass(UCoverageUnsupportedFindComponentProbe::StaticClass());
				}
			}
			)AS"),{TEXT("unresolved-call:FindComponentByClass")},false);}
struct FBindFixture_RuntimeComponentOperationsTests_ComponentOperations_0 : ::AngelscriptBindTest::FBindTestFixtureBase
{
	using ComponentOperations = FBindFixture_RuntimeComponentOperationsTests_ComponentOperations_0;

	void ComponentActivation()
	{

        FComponentOperationFixture Fixture;
        const FString ScriptSource=TEXT(R"AS(
			UCLASS()
			class UCoverageActivationComponent : UActorComponent
			{
			}

			UCLASS()
			class ACoverageComponentActivationActor : AActor
			{
				UPROPERTY(DefaultComponent)
				UCoverageActivationComponent TestComp;

				UPROPERTY()
				bool InitiallyActive = false;

				UPROPERTY()
				bool AfterDeactivate = true;

				UPROPERTY()
				bool AfterReactivate = false;

				UFUNCTION(BlueprintOverride)
				void BeginPlay()
				{
					InitiallyActive = TestComp.IsActive();

					TestComp.Deactivate();
					AfterDeactivate = TestComp.IsActive();

					TestComp.Activate(true);
					AfterReactivate = TestComp.IsActive();
				}
			}
			)AS");
        const bool Started=Fixture.Load(ScriptSource,TEXT("ASCoverageComponentActivation.as"));
        if(!Started)TestRunner->AddError(Fixture.Error);
        UClass* ScriptClass=Started?Fixture.Runtime.FindScriptClass(TEXT("ACoverageComponentActivationActor")):nullptr;
		ASSERT_THAT(IsNotNull(ScriptClass, TEXT("Component activation actor should compile")));
		if (ScriptClass == nullptr)
		{
			return;
		}

		AActor* Actor = Fixture.Spawn(ScriptClass);
		ASSERT_THAT(IsNotNull(Actor, TEXT("Component activation actor should spawn")));
		if (Actor == nullptr)
		{
			return;
		}
		Fixture.BeginPlay();

		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("InitiallyActive"), false, TEXT("Script actor component should start inactive until explicitly activated"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("AfterDeactivate"), false, TEXT("Component should be inactive after Deactivate"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("AfterReactivate"), true, TEXT("Component should be active after Activate"))));
	}

	void ComponentRegistrationAndActivation()
	{

        FComponentOperationFixture Fixture;
        const FString ScriptSource=TEXT(R"AS(
			UCLASS()
			class UCoverageRuntimeLogicComponent : UActorComponent
			{
				UPROPERTY()
				int Value = 17;
			}

			UCLASS()
			class ACoverageComponentRegistrationActivationActor : AActor
			{
				UPROPERTY()
				UCoverageRuntimeLogicComponent RuntimeComp;

				UPROPERTY()
				bool RegisteredAfterCreate = false;

				UPROPERTY()
				bool ActiveAfterActivate = false;

				UPROPERTY()
				bool InactiveAfterDeactivate = false;

				UPROPERTY()
				bool OwnerMatched = false;

				UPROPERTY()
				bool WorldMatched = false;

				UFUNCTION(BlueprintOverride)
				void BeginPlay()
				{
					RuntimeComp = UCoverageRuntimeLogicComponent::Create(this, FName("RuntimeComp"));
					RegisteredAfterCreate = RuntimeComp != nullptr;

					RuntimeComp.Activate(true);
					ActiveAfterActivate = RuntimeComp.IsActive();

					RuntimeComp.Deactivate();
					InactiveAfterDeactivate = !RuntimeComp.IsActive();

					OwnerMatched = RuntimeComp.GetOwner() == this;
					WorldMatched = RuntimeComp.GetWorld() == GetWorld();
				}
			}
			)AS");
        const bool Started=Fixture.Load(ScriptSource,TEXT("ASCoverageComponentRegistrationActivation.as"));
        if(!Started)TestRunner->AddError(Fixture.Error);
        UClass* ScriptClass=Started?Fixture.Runtime.FindScriptClass(TEXT("ACoverageComponentRegistrationActivationActor")):nullptr;
		ASSERT_THAT(IsNotNull(ScriptClass, TEXT("Component registration/activation actor should compile")));
		if (ScriptClass == nullptr)
		{
			return;
		}

		AActor* Actor = Fixture.Spawn(ScriptClass);
		ASSERT_THAT(IsNotNull(Actor, TEXT("Component registration/activation actor should spawn")));
		if (Actor == nullptr)
		{
			return;
		}
		Fixture.BeginPlay();

		ASSERT_THAT(IsTrue(ExpectBoolByPath(*TestRunner, Actor, TEXT("RegisteredAfterCreate"), true, TEXT("Create should return a component"))));
		ASSERT_THAT(IsTrue(ExpectComponentRegisteredByPath(*TestRunner, Actor, TEXT("RuntimeComp"), true, TEXT("Create should register the runtime component"))));
		ASSERT_THAT(IsTrue(ExpectBoolByPath(*TestRunner, Actor, TEXT("ActiveAfterActivate"), true, TEXT("Activate should set component active"))));
		ASSERT_THAT(IsTrue(ExpectBoolByPath(*TestRunner, Actor, TEXT("InactiveAfterDeactivate"), true, TEXT("Deactivate should clear component active"))));
		ASSERT_THAT(IsTrue(ExpectBoolByPath(*TestRunner, Actor, TEXT("OwnerMatched"), true, TEXT("GetOwner should return the owning actor"))));
		ASSERT_THAT(IsTrue(ExpectBoolByPath(*TestRunner, Actor, TEXT("WorldMatched"), true, TEXT("GetWorld should match actor world"))));

		ASSERT_THAT(IsTrue(ExpectUnsupportedActorComponentRegistrationSurface(
			*TestRunner,
			TEXT("ASCoverageComponentRegistrationActivationUnsupportedRegistration"))));
	}
	void ComponentFinding()
	{

        FComponentOperationFixture Fixture;
        const FString ScriptSource=TEXT(R"AS(
			UCLASS()
			class UCoverageFindingLogicComponent : UActorComponent
			{
			}

			UCLASS()
			class ACoverageComponentFindingActor : AActor
			{
				UPROPERTY(DefaultComponent, RootComponent)
				USceneComponent Root;

				UPROPERTY(DefaultComponent, Attach=Root)
				USceneComponent Child1;

				UPROPERTY(DefaultComponent, Attach=Root)
				USceneComponent Child2;

				UPROPERTY(DefaultComponent)
				UCoverageFindingLogicComponent LogicComp;

				UPROPERTY()
				bool FoundSingleComponent = false;

				UPROPERTY()
				int SceneComponentCount = 0;

				UFUNCTION(BlueprintOverride)
				void BeginPlay()
				{
					UActorComponent FoundComp = GetComponentByClass(UActorComponent::StaticClass());
					FoundSingleComponent = (FoundComp != nullptr);

					TArray<USceneComponent> SceneComps;
					GetComponentsByClass(USceneComponent::StaticClass(), SceneComps);
					SceneComponentCount = SceneComps.Num();
				}
			}
			)AS");
        const bool Started=Fixture.Load(ScriptSource,TEXT("ASCoverageComponentFinding.as"));
        if(!Started)TestRunner->AddError(Fixture.Error);
        UClass* ScriptClass=Started?Fixture.Runtime.FindScriptClass(TEXT("ACoverageComponentFindingActor")):nullptr;
		ASSERT_THAT(IsNotNull(ScriptClass, TEXT("Component finding actor should compile")));
		if (ScriptClass == nullptr)
		{
			return;
		}

		AActor* Actor = Fixture.Spawn(ScriptClass);
		ASSERT_THAT(IsNotNull(Actor, TEXT("Component finding actor should spawn")));
		if (Actor == nullptr)
		{
			return;
		}
		Fixture.BeginPlay();

		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("FoundSingleComponent"), true, TEXT("GetComponentByClass should find a component"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FIntProperty, int32>(*TestRunner, Actor, TEXT("SceneComponentCount"), 3, TEXT("Should find 3 scene components"))));

		ASSERT_THAT(IsTrue(ExpectUnsupportedFindComponentByClassSurface(
			*TestRunner,
			TEXT("ASCoverageComponentFindingByClassUnsupportedFindComponentByClass"))));
	}
	void ComponentFindingByClassAndTag()
	{

        FComponentOperationFixture Fixture;
        const FString ScriptSource=TEXT(R"AS(
			UCLASS()
			class UCoverageFindBaseComponent : UActorComponent
			{
			}

			UCLASS()
			class UCoverageFindDerivedComponent : UCoverageFindBaseComponent
			{
			}

			UCLASS()
			class ACoverageComponentFindingByClassAndTagActor : AActor
			{
				UPROPERTY(DefaultComponent)
				UCoverageFindDerivedComponent DerivedA;

				UPROPERTY(DefaultComponent)
				UCoverageFindDerivedComponent DerivedB;

				UPROPERTY()
				bool GetComponentByClassFound = false;

				UPROPERTY()
				int TaggedComponentCount = 0;

				UPROPERTY()
				int TaggedQueryCount = 0;

				UPROPERTY()
				int DerivedComponentCount = 0;

				UFUNCTION(BlueprintOverride)
				void BeginPlay()
				{
					DerivedA.ComponentTags.Add(FName("CoverageTag"));
					DerivedB.ComponentTags.Add(FName("CoverageTag"));

					UActorComponent FoundBase = GetComponentByClass(UCoverageFindBaseComponent::StaticClass());
					GetComponentByClassFound = FoundBase != nullptr;

					TArray<UActorComponent> AllComponents;
					GetComponentsByClass(UActorComponent::StaticClass(), AllComponents);
					for (UActorComponent Component : AllComponents)
					{
						if (Component.ComponentHasTag(FName("CoverageTag")))
						{
							TaggedComponentCount++;
						}
					}

					TArray<UActorComponent> TaggedComponents = GetComponentsByTag(UActorComponent::StaticClass(), FName("CoverageTag"));
					TaggedQueryCount = TaggedComponents.Num();

					TArray<UCoverageFindDerivedComponent> DerivedComponents;
					GetComponentsByClass(UCoverageFindDerivedComponent::StaticClass(), DerivedComponents);
					DerivedComponentCount = DerivedComponents.Num();
				}
			}
			)AS");
        const bool Started=Fixture.Load(ScriptSource,TEXT("ASCoverageComponentFindingByClassAndTag.as"));
        if(!Started)TestRunner->AddError(Fixture.Error);
        UClass* ScriptClass=Started?Fixture.Runtime.FindScriptClass(TEXT("ACoverageComponentFindingByClassAndTagActor")):nullptr;
		ASSERT_THAT(IsNotNull(ScriptClass, TEXT("Component class/tag finding actor should compile")));
		if (ScriptClass == nullptr)
		{
			return;
		}

		AActor* Actor = Fixture.Spawn(ScriptClass);
		ASSERT_THAT(IsNotNull(Actor, TEXT("Component class/tag finding actor should spawn")));
		if (Actor == nullptr)
		{
			return;
		}
		Fixture.BeginPlay();

		ASSERT_THAT(IsTrue(ExpectBoolByPath(*TestRunner, Actor, TEXT("GetComponentByClassFound"), true, TEXT("GetComponentByClass should find a derived component through base class"))));
		ASSERT_THAT(IsTrue(ExpectIntByPath(*TestRunner, Actor, TEXT("TaggedComponentCount"), 2, TEXT("ComponentHasTag should identify both tagged components after class lookup"))));
		ASSERT_THAT(IsTrue(ExpectIntByPath(*TestRunner, Actor, TEXT("TaggedQueryCount"), 2, TEXT("GetComponentsByTag should return both tagged components"))));
		ASSERT_THAT(IsTrue(ExpectIntByPath(*TestRunner, Actor, TEXT("DerivedComponentCount"), 2, TEXT("GetComponentsByClass should find both derived components"))));
	}

	void ComponentTags()
	{

        FComponentOperationFixture Fixture;
        const FString ScriptSource=TEXT(R"AS(
			UCLASS()
			class UCoverageTagsComponent : UActorComponent
			{
			}

			UCLASS()
			class ACoverageComponentTagsActor : AActor
			{
				UPROPERTY(DefaultComponent)
				UCoverageTagsComponent TestComp;

				UPROPERTY()
				bool HasTestTag = false;

				UPROPERTY()
				bool HasOtherTag = false;

				UPROPERTY()
				int TagCount = 0;

				UFUNCTION(BlueprintOverride)
				void BeginPlay()
				{
					TestComp.ComponentTags.Add(FName("TestTag"));
					TestComp.ComponentTags.Add(FName("AnotherTag"));

					HasTestTag = TestComp.ComponentHasTag(FName("TestTag"));
					HasOtherTag = TestComp.ComponentHasTag(FName("OtherTag"));
					TagCount = TestComp.ComponentTags.Num();
				}
			}
			)AS");
        const bool Started=Fixture.Load(ScriptSource,TEXT("ASCoverageComponentTags.as"));
        if(!Started)TestRunner->AddError(Fixture.Error);
        UClass* ScriptClass=Started?Fixture.Runtime.FindScriptClass(TEXT("ACoverageComponentTagsActor")):nullptr;
		ASSERT_THAT(IsNotNull(ScriptClass, TEXT("Component tags actor should compile")));
		if (ScriptClass == nullptr)
		{
			return;
		}

		AActor* Actor = Fixture.Spawn(ScriptClass);
		ASSERT_THAT(IsNotNull(Actor, TEXT("Component tags actor should spawn")));
		if (Actor == nullptr)
		{
			return;
		}
		Fixture.BeginPlay();

		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("HasTestTag"), true, TEXT("Should have TestTag"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("HasOtherTag"), false, TEXT("Should not have OtherTag"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FIntProperty, int32>(*TestRunner, Actor, TEXT("TagCount"), 2, TEXT("Should have 2 tags"))));
	}

	void ComponentManualNewObjectRegistration()
	{

        FComponentOperationFixture Fixture;
        const FString ScriptSource=TEXT(R"AS(
			UCLASS()
			class UCoverageManualNewObjectComponent : UActorComponent
			{
				UPROPERTY()
				int BaseValue = 29;

				UFUNCTION()
				int AddValue(int ExtraValue)
				{
					return BaseValue + ExtraValue;
				}
			}

			UCLASS()
			class ACoverageComponentManualNewObjectActor : AActor
			{
				UPROPERTY()
				UCoverageManualNewObjectComponent ManualComp;

				UPROPERTY()
				bool NewObjectCreated = false;

				UPROPERTY()
				bool OwnerBeforeRegisterMatched = false;

				UPROPERTY()
				bool WorldBeforeRegisterMatched = false;

				UPROPERTY()
				bool TaggedAfterRegister = false;

				UPROPERTY()
				bool ActiveAfterActivate = false;

				UPROPERTY()
				bool InactiveAfterDeactivate = false;

				UPROPERTY()
				int CustomMethodValue = 0;

				UFUNCTION(BlueprintOverride)
				void BeginPlay()
				{
					ManualComp = Cast<UCoverageManualNewObjectComponent>(NewObject(this, UCoverageManualNewObjectComponent::StaticClass(), FName("ManualNewObjectComp"), true));
					NewObjectCreated = ManualComp != nullptr;
					if (ManualComp == nullptr)
					{
						return;
					}

					OwnerBeforeRegisterMatched = ManualComp.GetOwner() == this;
					WorldBeforeRegisterMatched = ManualComp.GetWorld() == GetWorld();
					ManualComp.ComponentTags.Add(FName("ManualNewObject"));

					TaggedAfterRegister = ManualComp.ComponentHasTag(FName("ManualNewObject"));

					ManualComp.Activate(true);
					ActiveAfterActivate = ManualComp.IsActive();

					ManualComp.Deactivate();
					InactiveAfterDeactivate = !ManualComp.IsActive();

					CustomMethodValue = ManualComp.AddValue(13);
				}
			}
			)AS");
        const bool Started=Fixture.Load(ScriptSource,TEXT("ASCoverageComponentManualNewObjectRegistration.as"));
        if(!Started)TestRunner->AddError(Fixture.Error);
        UClass* ScriptClass=Started?Fixture.Runtime.FindScriptClass(TEXT("ACoverageComponentManualNewObjectActor")):nullptr;
		ASSERT_THAT(IsNotNull(ScriptClass, TEXT("Manual NewObject component actor should compile")));
		if (ScriptClass == nullptr)
		{
			return;
		}

		AActor* Actor = Fixture.Spawn(ScriptClass);
		ASSERT_THAT(IsNotNull(Actor, TEXT("Manual NewObject component actor should spawn")));
		if (Actor == nullptr)
		{
			return;
		}
		Fixture.BeginPlay();

		ASSERT_THAT(IsTrue(ExpectBoolByPath(*TestRunner, Actor, TEXT("NewObjectCreated"), true, TEXT("NewObject should create a script component instance"))));
		ASSERT_THAT(IsTrue(ExpectComponentRegisteredByPath(*TestRunner, Actor, TEXT("ManualComp"), false, TEXT("NewObject component should start unregistered before native registration"))));
		ASSERT_THAT(IsTrue(ExpectBoolByPath(*TestRunner, Actor, TEXT("OwnerBeforeRegisterMatched"), true, TEXT("NewObject component should resolve its actor owner before registration"))));
		ASSERT_THAT(IsTrue(ExpectBoolByPath(*TestRunner, Actor, TEXT("WorldBeforeRegisterMatched"), true, TEXT("NewObject component should resolve owner world before registration"))));
		ASSERT_THAT(IsTrue(ExpectBoolByPath(*TestRunner, Actor, TEXT("TaggedAfterRegister"), true, TEXT("ComponentTags should work on the manually registered component"))));
		ASSERT_THAT(IsTrue(ExpectBoolByPath(*TestRunner, Actor, TEXT("ActiveAfterActivate"), true, TEXT("Activate should set the manually registered component active"))));
		ASSERT_THAT(IsTrue(ExpectBoolByPath(*TestRunner, Actor, TEXT("InactiveAfterDeactivate"), true, TEXT("Deactivate should clear active state on the manually registered component"))));
		ASSERT_THAT(IsTrue(ExpectIntByPath(*TestRunner, Actor, TEXT("CustomMethodValue"), 42, TEXT("Script component custom method should execute on the NewObject instance"))));

		UObject* ManualComponentObject = nullptr;
		ASSERT_THAT(IsTrue(ReadObjectByPath(*TestRunner, Actor, TEXT("ManualComp"), ManualComponentObject, TEXT("ManualComp should be readable"))));
		UActorComponent* ManualComponent = Cast<UActorComponent>(ManualComponentObject);
		ASSERT_THAT(IsNotNull(ManualComponent, TEXT("ManualComp should be an actor component")));
		if (ManualComponent == nullptr)
		{
			return;
		}

		ManualComponent->RegisterComponent();
		ASSERT_THAT(IsTrue(ManualComponent->IsRegistered(), TEXT("Native RegisterComponent should register the NewObject component")));
		ASSERT_THAT(AreEqual(1, CountRegisteredComponentsByClass(Actor, ManualComponent->GetClass()), TEXT("Native component lookup should find the manually registered component")));
		ManualComponent->UnregisterComponent();
		ASSERT_THAT(IsFalse(ManualComponent->IsRegistered(), TEXT("Native UnregisterComponent should unregister the NewObject component")));
		ManualComponent->RegisterComponent();
		ASSERT_THAT(IsTrue(ManualComponent->IsRegistered(), TEXT("Native RegisterComponent should allow the component to register again")));
	}

	void ComponentRuntimeTickIntervalControl()
	{

        FComponentOperationFixture Fixture;
        const FString ScriptSource=TEXT(R"AS(
			UCLASS()
			class UCoverageRuntimeTickIntervalComponent : UActorComponent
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
			class ACoverageComponentRuntimeTickIntervalActor : AActor
			{
				UPROPERTY(DefaultComponent)
				UCoverageRuntimeTickIntervalComponent TickComp;

				UPROPERTY()
				bool InitiallyDisabled = false;

				UPROPERTY()
				bool EnabledAfterToggle = false;

				UPROPERTY()
				bool DisabledAfterToggle = false;

				UPROPERTY()
				float InitialInterval = 0.0f;

				UPROPERTY()
				float UpdatedInterval = 0.0f;

				UPROPERTY()
				float SecondUpdatedInterval = 0.0f;

				UFUNCTION(BlueprintOverride)
				void BeginPlay()
				{
					InitiallyDisabled = !TickComp.IsComponentTickEnabled();
					InitialInterval = TickComp.GetComponentTickInterval();

					TickComp.SetComponentTickInterval(0.25f);
					UpdatedInterval = TickComp.GetComponentTickInterval();

					TickComp.SetComponentTickInterval(0.05f);
					SecondUpdatedInterval = TickComp.GetComponentTickInterval();

					TickComp.SetComponentTickEnabled(true);
					EnabledAfterToggle = TickComp.IsComponentTickEnabled();
				}

				UFUNCTION()
				void DisableRuntimeTick()
				{
					TickComp.SetComponentTickEnabled(false);
					DisabledAfterToggle = !TickComp.IsComponentTickEnabled();
				}
			}
			)AS");
        const bool Started=Fixture.Load(ScriptSource,TEXT("ASCoverageComponentRuntimeTickIntervalControl.as"));
        if(!Started)TestRunner->AddError(Fixture.Error);
        UClass* ScriptClass=Started?Fixture.Runtime.FindScriptClass(TEXT("ACoverageComponentRuntimeTickIntervalActor")):nullptr;
		ASSERT_THAT(IsNotNull(ScriptClass, TEXT("Runtime tick interval actor should compile")));
		if (ScriptClass == nullptr)
		{
			return;
		}

		AActor* Actor = Fixture.Spawn(ScriptClass);
		ASSERT_THAT(IsNotNull(Actor, TEXT("Runtime tick interval actor should spawn")));
		if (Actor == nullptr)
		{
			return;
		}

		UObject* TickComponentObject = nullptr;
		ASSERT_THAT(IsTrue(ReadObjectByPath(*TestRunner, Actor, TEXT("TickComp"), TickComponentObject, TEXT("TickComp should be readable"))));
		UActorComponent* TickComponent = Cast<UActorComponent>(TickComponentObject);
		ASSERT_THAT(IsNotNull(TickComponent, TEXT("TickComp should be an actor component")));
		if (TickComponent == nullptr)
		{
			return;
		}
		TickComponent->PrimaryComponentTick.bCanEverTick = true;
		TickComponent->PrimaryComponentTick.TickInterval = 0.125f;
		TickComponent->SetComponentTickEnabled(false);
		Fixture.BeginPlay();

		ASSERT_THAT(IsTrue(ExpectBoolByPath(*TestRunner, Actor, TEXT("InitiallyDisabled"), false, TEXT("Script component tick override should remain enabled during BeginPlay"))));
		ASSERT_THAT(IsTrue(ExpectBoolByPath(*TestRunner, Actor, TEXT("EnabledAfterToggle"), true, TEXT("SetComponentTickEnabled(true) should enable runtime ticking"))));

		double InitialInterval = 0.0;
		double UpdatedInterval = 0.0;
		double SecondUpdatedInterval = 0.0;
		ASSERT_THAT(IsTrue(GetByPath<FDoubleProperty, double>(*TestRunner, Actor, TEXT("InitialInterval"), InitialInterval), TEXT("InitialInterval should be readable")));
		ASSERT_THAT(IsTrue(GetByPath<FDoubleProperty, double>(*TestRunner, Actor, TEXT("UpdatedInterval"), UpdatedInterval), TEXT("UpdatedInterval should be readable")));
		ASSERT_THAT(IsTrue(GetByPath<FDoubleProperty, double>(*TestRunner, Actor, TEXT("SecondUpdatedInterval"), SecondUpdatedInterval), TEXT("SecondUpdatedInterval should be readable")));
		ASSERT_THAT(IsTrue(FMath::IsNearlyEqual(InitialInterval, 0.125, 0.01), TEXT("Initial tick interval should come from the default tick config")));
		ASSERT_THAT(IsTrue(FMath::IsNearlyEqual(UpdatedInterval, 0.25, 0.01), TEXT("SetComponentTickInterval should update the readable interval")));
		ASSERT_THAT(IsTrue(FMath::IsNearlyEqual(SecondUpdatedInterval, 0.05, 0.01), TEXT("SetComponentTickInterval should support repeated interval updates")));

		Fixture.TickWorld( 0.05f, 2);

		int32 TickCountAfterEnabled = 0;
		ASSERT_THAT(IsTrue(ReadIntByPath(*TestRunner, TickComponent, TEXT("TickCount"), TickCountAfterEnabled, TEXT("Tick count should be readable after enabling tick"))));
		ASSERT_THAT(IsTrue(TickCountAfterEnabled > 0, TEXT("Enabled component tick should execute after world ticks")));

		FNativeVoidInvoker DisableInvoker(*TestRunner, Actor, FName(TEXT("DisableRuntimeTick")));
		ASSERT_THAT(IsTrue(DisableInvoker.IsValid(), TEXT("DisableRuntimeTick should be invokable")));
		if (!DisableInvoker.IsValid())
		{
			return;
		}
		ASSERT_THAT(IsTrue(DisableInvoker.Call(), TEXT("DisableRuntimeTick should execute")));
		ASSERT_THAT(IsTrue(ExpectBoolByPath(*TestRunner, Actor, TEXT("DisabledAfterToggle"), true, TEXT("SetComponentTickEnabled(false) should disable runtime ticking"))));

		Fixture.TickWorld( 0.05f, 2);

		int32 TickCountAfterDisabled = 0;
		ASSERT_THAT(IsTrue(ReadIntByPath(*TestRunner, TickComponent, TEXT("TickCount"), TickCountAfterDisabled, TEXT("Tick count should be readable after disabling tick"))));
		ASSERT_THAT(AreEqual(TickCountAfterEnabled, TickCountAfterDisabled, TEXT("Disabled component tick should not run during later world ticks")));
	}

};

TEST_CASE("AngelscriptBind.Game.ComponentOperations.ComponentActivation", "[Game][ComponentOperations]")
{
	FBindFixture_RuntimeComponentOperationsTests_ComponentOperations_0 FixtureInstance;
	FixtureInstance.ComponentActivation();
}
TEST_CASE("AngelscriptBind.Game.ComponentOperations.ComponentRegistrationAndActivation", "[Game][ComponentOperations]")
{
	FBindFixture_RuntimeComponentOperationsTests_ComponentOperations_0 FixtureInstance;
	FixtureInstance.ComponentRegistrationAndActivation();
}
TEST_CASE("AngelscriptBind.Game.ComponentOperations.ComponentFinding", "[Game][ComponentOperations]")
{
	FBindFixture_RuntimeComponentOperationsTests_ComponentOperations_0 FixtureInstance;
	FixtureInstance.ComponentFinding();
}
TEST_CASE("AngelscriptBind.Game.ComponentOperations.ComponentFindingByClassAndTag", "[Game][ComponentOperations]")
{
	FBindFixture_RuntimeComponentOperationsTests_ComponentOperations_0 FixtureInstance;
	FixtureInstance.ComponentFindingByClassAndTag();
}
TEST_CASE("AngelscriptBind.Game.ComponentOperations.ComponentTags", "[Game][ComponentOperations]")
{
	FBindFixture_RuntimeComponentOperationsTests_ComponentOperations_0 FixtureInstance;
	FixtureInstance.ComponentTags();
}
TEST_CASE("AngelscriptBind.Game.ComponentOperations.ComponentManualNewObjectRegistration", "[Game][ComponentOperations]")
{
	FBindFixture_RuntimeComponentOperationsTests_ComponentOperations_0 FixtureInstance;
	FixtureInstance.ComponentManualNewObjectRegistration();
}
TEST_CASE("AngelscriptBind.Game.ComponentOperations.ComponentRuntimeTickIntervalControl", "[Game][ComponentOperations]")
{
	FBindFixture_RuntimeComponentOperationsTests_ComponentOperations_0 FixtureInstance;
	FixtureInstance.ComponentRuntimeTickIntervalControl();
}

}
#endif
