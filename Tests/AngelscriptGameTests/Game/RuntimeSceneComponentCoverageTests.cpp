#include "BindTestHarness.h"
#include "Game/HeadlessGameWorld.h"
#include "Core/AngelscriptEngine.h"
#include "Components/ActorComponent.h"
#include "Components/SceneComponent.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "Engine/EngineBaseTypes.h"
#include "GameFramework/Actor.h"
#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Guid.h"
#include "Misc/Paths.h"
#include "UObject/StrongObjectPtr.h"
#include "UObject/UnrealType.h"
#include "RuntimeNetworkWorldTestUtils.h"

#if WITH_ANGELSCRIPT_TESTS
namespace AngelscriptRuntimeSceneComponentTests
{
	struct FSceneComponentWorldFixture
	{
		AngelscriptNetworkTestUtils::FScopedInactiveWorldCleanup InactiveWorldCleanup;
		TStrongObjectPtr<UGameInstance> Instance;
		UWorld* World = nullptr;
		bool Create(UClass* GameModeClass = nullptr)
		{
			if (!GEngine) return false;
			InactiveWorldCleanup.Begin();
			Instance.Reset(NewObject<UGameInstance>(GEngine));
			AngelscriptBindTests::InitializeHeadlessStandalone(Instance, FName(*(TEXT("ASRuntimeWorld_") + FGuid::NewGuid().ToString(EGuidFormats::Digits))), GetTransientPackage());
			World = Instance->GetWorld(); if (!World) return false;
			FURL URL;
			const FString GameOption=GameModeClass?TEXT("game=")+GameModeClass->GetPathName():TEXT("game=/Script/Engine.GameModeBase");
			URL.AddOption(*GameOption);
			if (!World->SetGameMode(URL)) return false;
			World->InitializeActorsForPlay(URL);
			return World->AreActorsInitialized();
		}
		void Begin() { World->BeginPlay(); }
		void Tick()
		{
			// The engine loop advances this outside UWorld::Tick; synchronous tests must advance it too.
			++GFrameCounter;
			World->Tick(LEVELTICK_All, 0.02f);
		}
		void End() { if (World && World->HasBegunPlay()) World->EndPlay(EEndPlayReason::Quit); }
		void Destroy()
		{
			if (!World) { Instance.Reset(); return; }
			End(); if (!World->bIsTearingDown) World->BeginTearingDown();
			if (Instance) AngelscriptBindTests::ShutdownHeadlessGameInstance(Instance);
			GEngine->ShutdownWorldNetDriver(World);
			World->DestroyWorld(false); GEngine->DestroyWorldContext(World);
			World = nullptr; Instance.Reset();
		}
		~FSceneComponentWorldFixture() { Destroy(); }
	};

    struct FSceneComponentRuntime
    {
        const FString Id=FGuid::NewGuid().ToString(EGuidFormats::Digits);
        FAngelscriptEngine Runtime;
        FAutomationTestBase* Test=nullptr;
        bool Start(FAutomationTestBase& InTest,const FString& Source,const TCHAR* Filename)
        {
            Test=&InTest;
            const FString Root=FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("AgentTemp/ue-integration/restored-scene-components")/Id);
            if(!Test->TestTrue(TEXT("Write exact retained SceneComponent disk source"),IFileManager::Get().MakeDirectory(*Root,true)&&FFileHelper::SaveStringToFile(Source,*(Root/Filename))))return false;
            FAngelscriptEngineStartupRequest Request{true,true};Request.SourceRoots.Add(Root);Request.ScriptPackageName=TEXT("/Script/ASSceneComponents_")+Id;
            Runtime.Start(Request);return Test->TestTrue(*Runtime.GetDiagnostic(),Runtime.IsReady());
        }
    };
    static FString ASTEST_AS(const char* Source){return FString(UTF8_TO_TCHAR(Source));}
    UClass* CompileScriptModule(FAutomationTestBase& Test,FSceneComponentRuntime& Program,FName,const TCHAR* Filename,const FString& Source,const TCHAR* ClassName)
    {return Program.Start(Test,Source,Filename)?Program.Runtime.FindScriptClass(ClassName):nullptr;}
    struct FSceneActorSpawner
    {
        FSceneComponentWorldFixture Fixture;
        bool Initialized=false;
        void InitializeGameSubsystems(){Initialized=Fixture.Create();}
    };
    AActor* SpawnScriptActor(FAutomationTestBase& Test,FSceneActorSpawner& Spawner,UClass* Class)
    {
        if(!Test.TestTrue(TEXT("Real SceneComponent Game World initialized"),Spawner.Initialized))return nullptr;
        if(!Class||!Class->IsChildOf(AActor::StaticClass()))return nullptr;
        AActor* Actor=Spawner.Fixture.World->SpawnActor<AActor>(Class,FTransform::Identity);
        if(Actor)Test.TestTrue(TEXT("Script Actor belongs to the actual initialized World"),Actor->GetWorld()==Spawner.Fixture.World&&Actor->IsActorInitialized());
        return Actor;
    }
    void BeginPlayActor(FSceneComponentRuntime& Program,AActor& Actor)
    {
        FAutomationTestBase& Test=*Program.Test;
        UWorld* World=Actor.GetWorld();
        if(!Test.TestNotNull(TEXT("Actual SceneComponent World"),World))return;
        if(!Test.TestFalse(TEXT("World has not begun before native BeginPlay"),World->HasBegunPlay()))return;
        World->BeginPlay();
        bool Good=Test.TestTrue(TEXT("Native World BeginPlay completed"),World->HasBegunPlay());
        Good&=Test.TestTrue(TEXT("Native Actor BeginPlay completed"),Actor.HasActorBegunPlay());
        auto* Root=Actor.GetRootComponent();
        Good&=Test.TestNotNull(TEXT("Actual native root scene component"),Root);
        if(Root)Good&=Test.TestTrue(TEXT("Native root scene component registered in this World"),Root->IsRegistered()&&Root->GetWorld()==World&&Root->GetOwner()==&Actor);
        Good&=Test.TestNull(TEXT("Native SceneComponent BeginPlay leaves no ambient Engine"),FAngelscriptEngine::TryGetCurrentEngine());
        if(Good)Test.AddInfo(TEXT("SceneComponent native lifecycle: realWorld=1 nativeWorldBeginPlay=1 actorBegunPlay=1 rootRegistered=1 nativeOwnerAndWorld=1 ambientEngine=0"));
    }
    template<typename PropertyType,typename ValueType>
    bool GetByPath(FAutomationTestBase& Test,UObject* Object,FStringView Path,ValueType& Out)
    {
        const auto* Property=Object?FindFProperty<PropertyType>(Object->GetClass(),FName(*FString(Path))):nullptr;
        if(!Test.TestNotNull(*FString(Path),Property))return false;
        Out=Property->GetPropertyValue_InContainer(Object);return true;
    }
    template<typename PropertyType,typename ValueType>
    bool VerifyByPath(FAutomationTestBase& Test,UObject* Object,FStringView Path,const ValueType& Expected,const TCHAR* Message)
    {
        ValueType Value{};return GetByPath<PropertyType,ValueType>(Test,Object,Path,Value)&&Test.TestEqual(Message,Value,Expected);
    }
    bool ExpectBoolByPath(FAutomationTestBase& Test,UObject* Object,FStringView Path,bool Expected,const TCHAR* Message)
    {return VerifyByPath<FBoolProperty,bool>(Test,Object,Path,Expected,Message);}
    bool ExpectIntByPath(FAutomationTestBase& Test,UObject* Object,FStringView Path,int32 Expected,const TCHAR* Message)
    {return VerifyByPath<FIntProperty,int32>(Test,Object,Path,Expected,Message);}
    template<typename StructType>
    bool ReadStructByPath(FAutomationTestBase& Test,UObject* Object,FStringView Path,StructType& OutValue,const TCHAR* Message)
    {
        const auto* Property=Object?FindFProperty<FStructProperty>(Object->GetClass(),FName(*FString(Path))):nullptr;
        if(!Test.TestNotNull(Message,Property))return false;
        if(!Test.TestTrue(TEXT("Exact reflected native struct type"),Property->Struct==TBaseStructure<StructType>::Get()))return false;
        OutValue=*Property->ContainerPtrToValuePtr<StructType>(Object);return true;
    }

struct FBindFixture_RuntimeSceneComponentCoverageTests_SceneComponents_0 : ::AngelscriptBindTest::FBindTestFixtureBase
{
	using SceneComponents = FBindFixture_RuntimeSceneComponentCoverageTests_SceneComponents_0;

void SceneComponentWorldTransform()
	{
		FSceneComponentRuntime Engine;

		static const FName ModuleName(TEXT("ASCoverageSceneComponent_WorldTransform"));

		UClass* ScriptClass = CompileScriptModule(
			*TestRunner,
			Engine,
			ModuleName,
			TEXT("ASCoverageSceneComponentWorldTransform.as"),
			ASTEST_AS(R"AS(
			UCLASS()
			class ACoverageSceneComponentWorldTransformActor : AActor
			{
				UPROPERTY(DefaultComponent, RootComponent)
				USceneComponent Root;

				UPROPERTY()
				FVector InitialLocation;

				UPROPERTY()
				FVector NewLocation;

				UPROPERTY()
				FRotator NewRotation;

				UPROPERTY()
				FVector NewScale;

				UFUNCTION(BlueprintOverride)
				void BeginPlay()
				{
					InitialLocation = Root.GetWorldLocation();

					// Set world transform. SetWorldLocation/SetWorldRotation are reflective
					// K2_ binds with a required FHitResult&out sweep param (no AS defaults on
					// out params), so all four arguments must be supplied explicitly.
					FHitResult SweepHit;
					Root.SetWorldLocation(FVector(100.0f, 200.0f, 300.0f), false, SweepHit, false);
					Root.SetWorldRotation(FRotator(0.0f, 90.0f, 0.0f), false, SweepHit, false);
					Root.SetWorldScale3D(FVector(2.0f, 2.0f, 2.0f));

					// Read back
					NewLocation = Root.GetWorldLocation();
					NewRotation = Root.GetWorldRotation();
					// No direct world-scale getter is AS-bound; derive it from the world transform.
					NewScale = Root.GetComponentTransform().GetScale3D();
				}
			}
			)AS"),
			TEXT("ACoverageSceneComponentWorldTransformActor"));

		ASSERT_THAT(IsNotNull(ScriptClass, TEXT("Scene component world transform actor should compile")));
		if (ScriptClass == nullptr)
		{
			return;
		}

		FSceneActorSpawner Spawner;
		Spawner.InitializeGameSubsystems();
		AActor* Actor = SpawnScriptActor(*TestRunner, Spawner, ScriptClass);
		ASSERT_THAT(IsNotNull(Actor, TEXT("Scene component world transform actor should spawn")));
		if (Actor == nullptr)
		{
			return;
		}
		BeginPlayActor(Engine, *Actor);

		FVector NewLocation;
		ASSERT_THAT(IsTrue(ReadStructByPath(*TestRunner, Actor, TEXT("NewLocation"), NewLocation, TEXT("NewLocation should be readable"))));
		ASSERT_THAT(IsTrue(NewLocation.Equals(FVector(100.0f, 200.0f, 300.0f), 0.01f), TEXT("Location should be set correctly")));

		FRotator NewRotation;
		ASSERT_THAT(IsTrue(ReadStructByPath(*TestRunner, Actor, TEXT("NewRotation"), NewRotation, TEXT("NewRotation should be readable"))));
		ASSERT_THAT(IsTrue(NewRotation.Equals(FRotator(0.0f, 90.0f, 0.0f), 0.01f), TEXT("Rotation should be set correctly")));

		FVector NewScale;
		ASSERT_THAT(IsTrue(ReadStructByPath(*TestRunner, Actor, TEXT("NewScale"), NewScale, TEXT("NewScale should be readable"))));
		ASSERT_THAT(IsTrue(NewScale.Equals(FVector(2.0f, 2.0f, 2.0f), 0.01f), TEXT("Scale should be set correctly")));
	    TestRunner->AddInfo(TEXT("Retained SceneComponent: SceneComponentWorldTransform originalAssertions=8 originalScripts=1"));
	}

void SceneComponentRelativeTransform()
	{
		FSceneComponentRuntime Engine;

		static const FName ModuleName(TEXT("ASCoverageSceneComponent_RelativeTransform"));

		UClass* ScriptClass = CompileScriptModule(
			*TestRunner,
			Engine,
			ModuleName,
			TEXT("ASCoverageSceneComponentRelativeTransform.as"),
			ASTEST_AS(R"AS(
			UCLASS()
			class ACoverageSceneComponentRelativeTransformActor : AActor
			{
				UPROPERTY(DefaultComponent, RootComponent)
				USceneComponent Root;

				UPROPERTY(DefaultComponent, Attach=Root)
				USceneComponent Child;

				UPROPERTY()
				FVector ChildRelativeLocation;

				UPROPERTY()
				FRotator ChildRelativeRotation;

				UPROPERTY()
				FVector ChildWorldLocation;

				UFUNCTION(BlueprintOverride)
				void BeginPlay()
				{
					// Set root to known position
					FHitResult SweepHit;
					Root.SetWorldLocation(FVector(100.0f, 0.0f, 0.0f), false, SweepHit, false);

					// Set child relative transform
					Child.SetRelativeLocation(FVector(50.0f, 0.0f, 0.0f));
					Child.SetRelativeRotation(FRotator(0.0f, 45.0f, 0.0f));

					// Read back
					ChildRelativeLocation = Child.RelativeLocation;
					ChildRelativeRotation = Child.RelativeRotation;
					ChildWorldLocation = Child.GetWorldLocation();
				}
			}
			)AS"),
			TEXT("ACoverageSceneComponentRelativeTransformActor"));

		ASSERT_THAT(IsNotNull(ScriptClass, TEXT("Scene component relative transform actor should compile")));
		if (ScriptClass == nullptr)
		{
			return;
		}

		FSceneActorSpawner Spawner;
		Spawner.InitializeGameSubsystems();
		AActor* Actor = SpawnScriptActor(*TestRunner, Spawner, ScriptClass);
		ASSERT_THAT(IsNotNull(Actor, TEXT("Scene component relative transform actor should spawn")));
		if (Actor == nullptr)
		{
			return;
		}
		BeginPlayActor(Engine, *Actor);

		FVector RelativeLocation;
		ASSERT_THAT(IsTrue(ReadStructByPath(*TestRunner, Actor, TEXT("ChildRelativeLocation"), RelativeLocation, TEXT("ChildRelativeLocation should be readable"))));
		ASSERT_THAT(IsTrue(RelativeLocation.Equals(FVector(50.0f, 0.0f, 0.0f), 0.01f), TEXT("Relative location should be set correctly")));

		FRotator RelativeRotation;
		ASSERT_THAT(IsTrue(ReadStructByPath(*TestRunner, Actor, TEXT("ChildRelativeRotation"), RelativeRotation, TEXT("ChildRelativeRotation should be readable"))));
		ASSERT_THAT(IsTrue(RelativeRotation.Equals(FRotator(0.0f, 45.0f, 0.0f), 0.01f), TEXT("Relative rotation should be set correctly")));

		FVector WorldLocation;
		ASSERT_THAT(IsTrue(ReadStructByPath(*TestRunner, Actor, TEXT("ChildWorldLocation"), WorldLocation, TEXT("ChildWorldLocation should be readable"))));
		ASSERT_THAT(IsTrue(WorldLocation.Equals(FVector(150.0f, 0.0f, 0.0f), 0.01f), TEXT("World location should be calculated correctly")));
	    TestRunner->AddInfo(TEXT("Retained SceneComponent: SceneComponentRelativeTransform originalAssertions=8 originalScripts=1"));
	}

void SceneComponentAttachment()
	{
		FSceneComponentRuntime Engine;

		static const FName ModuleName(TEXT("ASCoverageSceneComponent_Attachment"));

		UClass* ScriptClass = CompileScriptModule(
			*TestRunner,
			Engine,
			ModuleName,
			TEXT("ASCoverageSceneComponentAttachment.as"),
			ASTEST_AS(R"AS(
			UCLASS()
			class ACoverageSceneComponentAttachmentActor : AActor
			{
				UPROPERTY(DefaultComponent, RootComponent)
				USceneComponent Root;

				UPROPERTY(DefaultComponent)
				USceneComponent Detached;

				UPROPERTY()
				bool InitiallyAttached = true;

				UPROPERTY()
				bool AfterAttach = false;

				UPROPERTY()
				bool AfterDetach = true;

				UFUNCTION(BlueprintOverride)
				void BeginPlay()
				{
					// DefaultComponents auto-attach to the root component at construction, so
					// detach first to establish a real "initially detached" baseline.
					Detached.DetachFromComponent(EDetachmentRule::KeepWorld, EDetachmentRule::KeepWorld, EDetachmentRule::KeepWorld, false);

					// Check initial state
					InitiallyAttached = Detached.IsAttachedTo(Root);

					// Attach
					Detached.AttachToComponent(Root, NAME_None, EAttachmentRule::KeepRelative, EAttachmentRule::KeepRelative, EAttachmentRule::KeepRelative, false);
					AfterAttach = Detached.IsAttachedTo(Root);

					// Detach
					// FDetachmentTransformRules has no AS-bound constructor; DetachFromComponent
					// takes the per-channel rules directly (Location, Rotation, Scale, bCallModify).
					Detached.DetachFromComponent(EDetachmentRule::KeepWorld, EDetachmentRule::KeepWorld, EDetachmentRule::KeepWorld, false);
					AfterDetach = Detached.IsAttachedTo(Root);
				}
			}
			)AS"),
			TEXT("ACoverageSceneComponentAttachmentActor"));

		ASSERT_THAT(IsNotNull(ScriptClass, TEXT("Scene component attachment actor should compile")));
		if (ScriptClass == nullptr)
		{
			return;
		}

		FSceneActorSpawner Spawner;
		Spawner.InitializeGameSubsystems();
		AActor* Actor = SpawnScriptActor(*TestRunner, Spawner, ScriptClass);
		ASSERT_THAT(IsNotNull(Actor, TEXT("Scene component attachment actor should spawn")));
		if (Actor == nullptr)
		{
			return;
		}
		BeginPlayActor(Engine, *Actor);

		ASSERT_THAT(IsTrue(ExpectBoolByPath(*TestRunner, Actor, TEXT("InitiallyAttached"), false, TEXT("Component should not be initially attached"))));
		ASSERT_THAT(IsTrue(ExpectBoolByPath(*TestRunner, Actor, TEXT("AfterAttach"), true, TEXT("Component should be attached after AttachToComponent"))));
		ASSERT_THAT(IsTrue(ExpectBoolByPath(*TestRunner, Actor, TEXT("AfterDetach"), false, TEXT("Component should be detached after DetachFromComponent"))));
	    TestRunner->AddInfo(TEXT("Retained SceneComponent: SceneComponentAttachment originalAssertions=5 originalScripts=1"));
	}

void SceneComponentAttachmentRules()
	{
		FSceneComponentRuntime Engine;

		static const FName ModuleName(TEXT("ASCoverageSceneComponent_AttachmentRules"));

		UClass* ScriptClass = CompileScriptModule(
			*TestRunner,
			Engine,
			ModuleName,
			TEXT("ASCoverageSceneComponentAttachmentRules.as"),
			ASTEST_AS(R"AS(
			UCLASS()
			class ACoverageSceneComponentAttachmentRulesActor : AActor
			{
				UPROPERTY(DefaultComponent, RootComponent)
				USceneComponent Root;

				UPROPERTY(DefaultComponent)
				USceneComponent TestComp1;

				UPROPERTY(DefaultComponent)
				USceneComponent TestComp2;

				UPROPERTY(DefaultComponent)
				USceneComponent TestComp3;

				UPROPERTY()
				FVector KeepWorldLocation;

				UPROPERTY()
				FVector KeepWorldRelativeLocation;

				UPROPERTY()
				FVector KeepRelativeLocation;

				UPROPERTY()
				FVector KeepRelativeRelativeLocation;

				UPROPERTY()
				FVector SnapToTargetLocation;

				UPROPERTY()
				FVector SnapToTargetRelativeLocation;

				UPROPERTY()
				bool KeepWorldAttachedToRoot = false;

				UPROPERTY()
				bool KeepRelativeAttachedToRoot = false;

				UPROPERTY()
				bool SnapToTargetAttachedToRoot = false;

				UPROPERTY()
				bool KeepWorldParentIsRoot = false;

				UPROPERTY()
				bool KeepRelativeParentIsRoot = false;

				UPROPERTY()
				bool SnapToTargetParentIsRoot = false;

				UPROPERTY()
				int RootChildrenCount = 0;

				UFUNCTION(BlueprintOverride)
				void BeginPlay()
				{
					// Set root to offset position
					FHitResult SweepHit;
					Root.SetWorldLocation(FVector(100.0f, 100.0f, 0.0f), false, SweepHit, false);

					// KeepWorld rule: world position unchanged
					TestComp1.SetWorldLocation(FVector(50.0f, 50.0f, 0.0f), false, SweepHit, false);
					TestComp1.AttachToComponent(Root, NAME_None, EAttachmentRule::KeepWorld, EAttachmentRule::KeepWorld, EAttachmentRule::KeepWorld, false);
					KeepWorldLocation = TestComp1.GetWorldLocation();
					KeepWorldRelativeLocation = TestComp1.RelativeLocation;
					KeepWorldAttachedToRoot = TestComp1.IsAttachedTo(Root);
					KeepWorldParentIsRoot = TestComp1.GetAttachParent() == Root;

					// KeepRelative rule: relative offset preserved
					TestComp2.SetRelativeLocation(FVector(20.0f, 0.0f, 0.0f));
					TestComp2.AttachToComponent(Root, NAME_None, EAttachmentRule::KeepRelative, EAttachmentRule::KeepRelative, EAttachmentRule::KeepRelative, false);
					KeepRelativeLocation = TestComp2.GetWorldLocation();
					KeepRelativeRelativeLocation = TestComp2.RelativeLocation;
					KeepRelativeAttachedToRoot = TestComp2.IsAttachedTo(Root);
					KeepRelativeParentIsRoot = TestComp2.GetAttachParent() == Root;

					// SnapToTarget rule: snaps to parent. TestComp3 is a DefaultComponent already
					// attached to Root, and AttachToComponent on an already-attached component with
					// the same parent/socket is a no-op in UE (the new rules are not re-applied).
					// Detach first (keeping world position) so the SnapToTarget rule genuinely runs.
					TestComp3.SetWorldLocation(FVector(200.0f, 200.0f, 0.0f), false, SweepHit, false);
					TestComp3.DetachFromComponent(EDetachmentRule::KeepWorld, EDetachmentRule::KeepWorld, EDetachmentRule::KeepWorld, false);
					TestComp3.AttachToComponent(Root, NAME_None, EAttachmentRule::SnapToTarget, EAttachmentRule::SnapToTarget, EAttachmentRule::SnapToTarget, false);
					SnapToTargetLocation = TestComp3.GetWorldLocation();
					SnapToTargetRelativeLocation = TestComp3.RelativeLocation;
					SnapToTargetAttachedToRoot = TestComp3.IsAttachedTo(Root);
					SnapToTargetParentIsRoot = TestComp3.GetAttachParent() == Root;

					// GetAttachChildren has no direct AS getter; GetChildrenComponents fills an
					// out array (bIncludeAllDescendants, Children&out).
					TArray<USceneComponent> RootChildren;
					Root.GetChildrenComponents(false, RootChildren);
					RootChildrenCount = RootChildren.Num();
				}
			}
			)AS"),
			TEXT("ACoverageSceneComponentAttachmentRulesActor"));

		ASSERT_THAT(IsNotNull(ScriptClass, TEXT("Scene component attachment rules actor should compile")));
		if (ScriptClass == nullptr)
		{
			return;
		}

		FSceneActorSpawner Spawner;
		Spawner.InitializeGameSubsystems();
		AActor* Actor = SpawnScriptActor(*TestRunner, Spawner, ScriptClass);
		ASSERT_THAT(IsNotNull(Actor, TEXT("Scene component attachment rules actor should spawn")));
		if (Actor == nullptr)
		{
			return;
		}
		BeginPlayActor(Engine, *Actor);

		// KeepWorld: should stay at (50, 50, 0)
		FVector KeepWorldLocation;
		const bool bReadKeepWorldLocation = ReadStructByPath(*TestRunner, Actor, TEXT("KeepWorldLocation"), KeepWorldLocation, TEXT("KeepWorldLocation should be readable"));
		ASSERT_THAT(IsTrue(bReadKeepWorldLocation, TEXT("KeepWorldLocation should be readable")));
		if (!bReadKeepWorldLocation)
		{
			return;
		}
		ASSERT_THAT(IsTrue(KeepWorldLocation.Equals(FVector(50.0f, 50.0f, 0.0f), 0.01f), TEXT("KeepWorld should preserve world location")));

		FVector KeepWorldRelativeLocation;
		const bool bReadKeepWorldRelativeLocation = ReadStructByPath(*TestRunner, Actor, TEXT("KeepWorldRelativeLocation"), KeepWorldRelativeLocation, TEXT("KeepWorldRelativeLocation should be readable"));
		ASSERT_THAT(IsTrue(bReadKeepWorldRelativeLocation, TEXT("KeepWorldRelativeLocation should be readable")));
		if (!bReadKeepWorldRelativeLocation)
		{
			return;
		}
		ASSERT_THAT(IsTrue(KeepWorldRelativeLocation.Equals(FVector(-50.0f, -50.0f, 0.0f), 0.01f), TEXT("KeepWorld should derive a relative offset that preserves world location")));

		// KeepRelative: should be root (100, 100, 0) + relative (20, 0, 0) = (120, 100, 0)
		FVector KeepRelativeLocation;
		const bool bReadKeepRelativeLocation = ReadStructByPath(*TestRunner, Actor, TEXT("KeepRelativeLocation"), KeepRelativeLocation, TEXT("KeepRelativeLocation should be readable"));
		ASSERT_THAT(IsTrue(bReadKeepRelativeLocation, TEXT("KeepRelativeLocation should be readable")));
		if (!bReadKeepRelativeLocation)
		{
			return;
		}
		ASSERT_THAT(IsTrue(KeepRelativeLocation.Equals(FVector(120.0f, 100.0f, 0.0f), 0.01f), TEXT("KeepRelative should preserve relative offset")));

		FVector KeepRelativeRelativeLocation;
		const bool bReadKeepRelativeRelativeLocation = ReadStructByPath(*TestRunner, Actor, TEXT("KeepRelativeRelativeLocation"), KeepRelativeRelativeLocation, TEXT("KeepRelativeRelativeLocation should be readable"));
		ASSERT_THAT(IsTrue(bReadKeepRelativeRelativeLocation, TEXT("KeepRelativeRelativeLocation should be readable")));
		if (!bReadKeepRelativeRelativeLocation)
		{
			return;
		}
		ASSERT_THAT(IsTrue(KeepRelativeRelativeLocation.Equals(FVector(20.0f, 0.0f, 0.0f), 0.01f), TEXT("KeepRelative should preserve relative location")));

		// SnapToTarget: should snap to root (100, 100, 0)
		FVector SnapToTargetLocation;
		const bool bReadSnapToTargetLocation = ReadStructByPath(*TestRunner, Actor, TEXT("SnapToTargetLocation"), SnapToTargetLocation, TEXT("SnapToTargetLocation should be readable"));
		ASSERT_THAT(IsTrue(bReadSnapToTargetLocation, TEXT("SnapToTargetLocation should be readable")));
		if (!bReadSnapToTargetLocation)
		{
			return;
		}
		ASSERT_THAT(IsTrue(SnapToTargetLocation.Equals(FVector(100.0f, 100.0f, 0.0f), 0.01f), TEXT("SnapToTarget should snap to parent location")));

		FVector SnapToTargetRelativeLocation;
		const bool bReadSnapToTargetRelativeLocation = ReadStructByPath(*TestRunner, Actor, TEXT("SnapToTargetRelativeLocation"), SnapToTargetRelativeLocation, TEXT("SnapToTargetRelativeLocation should be readable"));
		ASSERT_THAT(IsTrue(bReadSnapToTargetRelativeLocation, TEXT("SnapToTargetRelativeLocation should be readable")));
		if (!bReadSnapToTargetRelativeLocation)
		{
			return;
		}
		ASSERT_THAT(IsTrue(SnapToTargetRelativeLocation.Equals(FVector::ZeroVector, 0.01f), TEXT("SnapToTarget should zero relative location")));

		ASSERT_THAT(IsTrue(ExpectBoolByPath(*TestRunner, Actor, TEXT("KeepWorldAttachedToRoot"), true, TEXT("KeepWorld component should be attached to Root"))));
		ASSERT_THAT(IsTrue(ExpectBoolByPath(*TestRunner, Actor, TEXT("KeepRelativeAttachedToRoot"), true, TEXT("KeepRelative component should be attached to Root"))));
		ASSERT_THAT(IsTrue(ExpectBoolByPath(*TestRunner, Actor, TEXT("SnapToTargetAttachedToRoot"), true, TEXT("SnapToTarget component should be attached to Root"))));
		ASSERT_THAT(IsTrue(ExpectBoolByPath(*TestRunner, Actor, TEXT("KeepWorldParentIsRoot"), true, TEXT("KeepWorld component should report Root as attach parent"))));
		ASSERT_THAT(IsTrue(ExpectBoolByPath(*TestRunner, Actor, TEXT("KeepRelativeParentIsRoot"), true, TEXT("KeepRelative component should report Root as attach parent"))));
		ASSERT_THAT(IsTrue(ExpectBoolByPath(*TestRunner, Actor, TEXT("SnapToTargetParentIsRoot"), true, TEXT("SnapToTarget component should report Root as attach parent"))));
		ASSERT_THAT(IsTrue(ExpectIntByPath(*TestRunner, Actor, TEXT("RootChildrenCount"), 3, TEXT("Root should report all attachment-rule children"))));
	    TestRunner->AddInfo(TEXT("Retained SceneComponent: SceneComponentAttachmentRules originalAssertions=21 originalScripts=1"));
	}

void SceneComponentHierarchy()
	{
		FSceneComponentRuntime Engine;

		static const FName ModuleName(TEXT("ASCoverageSceneComponent_Hierarchy"));

		UClass* ScriptClass = CompileScriptModule(
			*TestRunner,
			Engine,
			ModuleName,
			TEXT("ASCoverageSceneComponentHierarchy.as"),
			ASTEST_AS(R"AS(
			UCLASS()
			class ACoverageSceneComponentHierarchyActor : AActor
			{
				UPROPERTY(DefaultComponent, RootComponent)
				USceneComponent Root;

				UPROPERTY(DefaultComponent, Attach=Root)
				USceneComponent Child1;

				UPROPERTY(DefaultComponent, Attach=Root)
				USceneComponent Child2;

				UPROPERTY(DefaultComponent, Attach=Child1)
				USceneComponent GrandChild;

				UPROPERTY()
				bool Child1HasParent = false;

				UPROPERTY()
				bool GrandChildParentIsChild1 = false;

				UPROPERTY()
				int RootChildrenCount = 0;

				UPROPERTY()
				int Child1ChildrenCount = 0;

				UFUNCTION(BlueprintOverride)
				void BeginPlay()
				{
					USceneComponent Child1Parent = Child1.GetAttachParent();
					Child1HasParent = (Child1Parent == Root);

					USceneComponent GrandChildParent = GrandChild.GetAttachParent();
					GrandChildParentIsChild1 = (GrandChildParent == Child1);

					TArray<USceneComponent> RootChildren;
					Root.GetChildrenComponents(false, RootChildren);
					RootChildrenCount = RootChildren.Num();

					TArray<USceneComponent> Child1Children;
					Child1.GetChildrenComponents(false, Child1Children);
					Child1ChildrenCount = Child1Children.Num();
				}
			}
			)AS"),
			TEXT("ACoverageSceneComponentHierarchyActor"));

		ASSERT_THAT(IsNotNull(ScriptClass, TEXT("Scene component hierarchy actor should compile")));
		if (ScriptClass == nullptr)
		{
			return;
		}

		FSceneActorSpawner Spawner;
		Spawner.InitializeGameSubsystems();
		AActor* Actor = SpawnScriptActor(*TestRunner, Spawner, ScriptClass);
		ASSERT_THAT(IsNotNull(Actor, TEXT("Scene component hierarchy actor should spawn")));
		if (Actor == nullptr)
		{
			return;
		}
		BeginPlayActor(Engine, *Actor);

		ASSERT_THAT(IsTrue(ExpectBoolByPath(*TestRunner, Actor, TEXT("Child1HasParent"), true, TEXT("Child1 should have Root as parent"))));
		ASSERT_THAT(IsTrue(ExpectBoolByPath(*TestRunner, Actor, TEXT("GrandChildParentIsChild1"), true, TEXT("GrandChild should have Child1 as parent"))));
		ASSERT_THAT(IsTrue(ExpectIntByPath(*TestRunner, Actor, TEXT("RootChildrenCount"), 2, TEXT("Root should have 2 children"))));
		ASSERT_THAT(IsTrue(ExpectIntByPath(*TestRunner, Actor, TEXT("Child1ChildrenCount"), 1, TEXT("Child1 should have 1 child"))));
	    TestRunner->AddInfo(TEXT("Retained SceneComponent: SceneComponentHierarchy originalAssertions=6 originalScripts=1"));
	}

void SceneComponentSocketAttachment()
	{
		FSceneComponentRuntime Engine;

		static const FName ModuleName(TEXT("ASCoverageSceneComponent_SocketAttachment"));

		UClass* ScriptClass = CompileScriptModule(
			*TestRunner,
			Engine,
			ModuleName,
			TEXT("ASCoverageSceneComponentSocketAttachment.as"),
			ASTEST_AS(R"AS(
			UCLASS()
			class ACoverageSceneComponentSocketAttachmentActor : AActor
			{
				UPROPERTY(DefaultComponent, RootComponent)
				USceneComponent Root;

				UPROPERTY(DefaultComponent, Attach=Root, AttachSocket="CoverageSocket")
				USceneComponent SocketChild;

				UPROPERTY(DefaultComponent)
				USceneComponent RuntimeAttached;

				UPROPERTY()
				FName DefaultAttachSocket;

				UPROPERTY()
				FName RuntimeAttachSocket;

				UPROPERTY()
				bool DefaultChildAttached = false;

				UPROPERTY()
				bool RuntimeChildAttached = false;

				UPROPERTY()
				bool RootSocketLocationMatchesRoot = false;

				UPROPERTY()
				bool ChildSocketLocationMatchesChild = false;

				UFUNCTION(BlueprintOverride)
				void BeginPlay()
				{
					DefaultChildAttached = SocketChild.GetAttachParent() == Root;
					DefaultAttachSocket = SocketChild.GetAttachSocketName();

					RuntimeAttached.AttachToComponent(Root, FName("RuntimeSocket"),
						EAttachmentRule::KeepRelative, EAttachmentRule::KeepRelative, EAttachmentRule::KeepRelative, false);
					RuntimeChildAttached = RuntimeAttached.GetAttachParent() == Root;
					RuntimeAttachSocket = RuntimeAttached.GetAttachSocketName();

					FVector RootLocation = Root.GetWorldLocation();
					RootSocketLocationMatchesRoot = Root.GetSocketLocation(FName("CoverageSocket")).Equals(RootLocation, 0.01f);

					FVector ChildLocation = SocketChild.GetWorldLocation();
					ChildSocketLocationMatchesChild = SocketChild.GetSocketLocation(NAME_None).Equals(ChildLocation, 0.01f);
				}
			}
			)AS"),
			TEXT("ACoverageSceneComponentSocketAttachmentActor"));

		ASSERT_THAT(IsNotNull(ScriptClass, TEXT("Scene component socket attachment actor should compile")));
		if (ScriptClass == nullptr)
		{
			return;
		}

		FSceneActorSpawner Spawner;
		Spawner.InitializeGameSubsystems();
		AActor* Actor = SpawnScriptActor(*TestRunner, Spawner, ScriptClass);
		ASSERT_THAT(IsNotNull(Actor, TEXT("Scene component socket attachment actor should spawn")));
		if (Actor == nullptr)
		{
			return;
		}
		BeginPlayActor(Engine, *Actor);

		FName DefaultAttachSocket = NAME_None;
		FName RuntimeAttachSocket = NAME_None;
		ASSERT_THAT(IsTrue(GetByPath<FNameProperty, FName>(*TestRunner, Actor, TEXT("DefaultAttachSocket"), DefaultAttachSocket), TEXT("DefaultAttachSocket should be readable")));
		ASSERT_THAT(IsTrue(GetByPath<FNameProperty, FName>(*TestRunner, Actor, TEXT("RuntimeAttachSocket"), RuntimeAttachSocket), TEXT("RuntimeAttachSocket should be readable")));
		ASSERT_THAT(AreEqual(FName(TEXT("CoverageSocket")), DefaultAttachSocket, TEXT("AttachSocket should persist to the default component runtime attachment")));
		ASSERT_THAT(AreEqual(FName(TEXT("RuntimeSocket")), RuntimeAttachSocket, TEXT("AttachToComponent socket parameter should persist to the runtime attachment")));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("DefaultChildAttached"), true, TEXT("AttachSocket child should attach to Root"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("RuntimeChildAttached"), true, TEXT("Runtime socket child should attach to Root"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("RootSocketLocationMatchesRoot"), true, TEXT("Scene component socket location should fall back to component transform"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("ChildSocketLocationMatchesChild"), true, TEXT("NAME_None socket location should match child transform"))));
	    TestRunner->AddInfo(TEXT("Retained SceneComponent: SceneComponentSocketAttachment originalAssertions=10 originalScripts=1"));
	}

void SceneComponentTags()
	{
		FSceneComponentRuntime Engine;

		static const FName ModuleName(TEXT("ASCoverageSceneComponent_Tags"));

		UClass* ScriptClass = CompileScriptModule(
			*TestRunner,
			Engine,
			ModuleName,
			TEXT("ASCoverageSceneComponentTags.as"),
			ASTEST_AS(R"AS(
			UCLASS()
			class ACoverageSceneComponentTagsActor : AActor
			{
				UPROPERTY(DefaultComponent, RootComponent)
				USceneComponent Root;

				UPROPERTY(DefaultComponent, Attach=Root)
				USceneComponent Child;

				UPROPERTY()
				bool RootHasCoverageTag = false;

				UPROPERTY()
				bool ChildHasCoverageTag = false;

				UPROPERTY()
				bool ChildRejectsMissingTag = false;

				UPROPERTY()
				int RootTagCount = 0;

				UPROPERTY()
				int ChildTagCount = 0;

				UFUNCTION(BlueprintOverride)
				void BeginPlay()
				{
					Root.ComponentTags.Add(FName("RootCoverageTag"));
					Child.ComponentTags.Add(FName("SceneCoverageTag"));
					Child.ComponentTags.Add(FName("SharedCoverageTag"));

					RootHasCoverageTag = Root.ComponentHasTag(FName("RootCoverageTag"));
					ChildHasCoverageTag = Child.ComponentHasTag(FName("SceneCoverageTag"));
					ChildRejectsMissingTag = !Child.ComponentHasTag(FName("MissingCoverageTag"));
					RootTagCount = Root.ComponentTags.Num();
					ChildTagCount = Child.ComponentTags.Num();
				}
			}
			)AS"),
			TEXT("ACoverageSceneComponentTagsActor"));

		ASSERT_THAT(IsNotNull(ScriptClass, TEXT("Scene component tags actor should compile")));
		if (ScriptClass == nullptr)
		{
			return;
		}

		FSceneActorSpawner Spawner;
		Spawner.InitializeGameSubsystems();
		AActor* Actor = SpawnScriptActor(*TestRunner, Spawner, ScriptClass);
		ASSERT_THAT(IsNotNull(Actor, TEXT("Scene component tags actor should spawn")));
		if (Actor == nullptr)
		{
			return;
		}
		BeginPlayActor(Engine, *Actor);

		ASSERT_THAT(IsTrue(ExpectBoolByPath(*TestRunner, Actor, TEXT("RootHasCoverageTag"), true, TEXT("Root scene component should report its tag"))));
		ASSERT_THAT(IsTrue(ExpectBoolByPath(*TestRunner, Actor, TEXT("ChildHasCoverageTag"), true, TEXT("Child scene component should report its tag"))));
		ASSERT_THAT(IsTrue(ExpectBoolByPath(*TestRunner, Actor, TEXT("ChildRejectsMissingTag"), true, TEXT("Child scene component should reject a missing tag"))));
		ASSERT_THAT(IsTrue(ExpectIntByPath(*TestRunner, Actor, TEXT("RootTagCount"), 1, TEXT("Root scene component should expose its ComponentTags array"))));
		ASSERT_THAT(IsTrue(ExpectIntByPath(*TestRunner, Actor, TEXT("ChildTagCount"), 2, TEXT("Child scene component should expose all ComponentTags entries"))));
	    TestRunner->AddInfo(TEXT("Retained SceneComponent: SceneComponentTags originalAssertions=7 originalScripts=1"));
	}

void SceneComponentCompleteTransform()
	{
		FSceneComponentRuntime Engine;

		static const FName ModuleName(TEXT("ASCoverageSceneComponent_CompleteTransform"));

		UClass* ScriptClass = CompileScriptModule(
			*TestRunner,
			Engine,
			ModuleName,
			TEXT("ASCoverageSceneComponentCompleteTransform.as"),
			ASTEST_AS(R"AS(
			UCLASS()
			class ACoverageSceneComponentCompleteTransformActor : AActor
			{
				UPROPERTY(DefaultComponent, RootComponent)
				USceneComponent Root;

				UPROPERTY()
				FVector FinalLocation;

				UPROPERTY()
				FRotator FinalRotation;

				UPROPERTY()
				FVector FinalScale;

				UFUNCTION(BlueprintOverride)
				void BeginPlay()
				{
					// Create and set a complete transform
					FTransform NewTransform;
					NewTransform.SetLocation(FVector(100.0f, 200.0f, 300.0f));
					NewTransform.SetRotation(FQuat(FRotator(10.0f, 20.0f, 30.0f)));
					NewTransform.SetScale3D(FVector(1.5f, 1.5f, 1.5f));

					// SetWorldTransform is a reflective K2_ bind requiring the sweep/teleport
					// arguments (FHitResult&out has no AS default).
					FHitResult SweepHit;
					Root.SetWorldTransform(NewTransform, false, SweepHit, false);

					// Read back using GetComponentTransform
					FTransform CurrentTransform = Root.GetComponentTransform();
					FinalLocation = CurrentTransform.GetLocation();
					FinalRotation = CurrentTransform.GetRotation().Rotator();
					FinalScale = CurrentTransform.GetScale3D();
				}
			}
			)AS"),
			TEXT("ACoverageSceneComponentCompleteTransformActor"));

		ASSERT_THAT(IsNotNull(ScriptClass, TEXT("Scene component complete transform actor should compile")));
		if (ScriptClass == nullptr)
		{
			return;
		}

		FSceneActorSpawner Spawner;
		Spawner.InitializeGameSubsystems();
		AActor* Actor = SpawnScriptActor(*TestRunner, Spawner, ScriptClass);
		ASSERT_THAT(IsNotNull(Actor, TEXT("Scene component complete transform actor should spawn")));
		if (Actor == nullptr)
		{
			return;
		}
		BeginPlayActor(Engine, *Actor);

		FVector FinalLocation;
		ASSERT_THAT(IsTrue(ReadStructByPath(*TestRunner, Actor, TEXT("FinalLocation"), FinalLocation, TEXT("FinalLocation should be readable"))));
		ASSERT_THAT(IsTrue(FinalLocation.Equals(FVector(100.0f, 200.0f, 300.0f), 0.01f), TEXT("Final location should match set transform")));

		FRotator FinalRotation;
		ASSERT_THAT(IsTrue(ReadStructByPath(*TestRunner, Actor, TEXT("FinalRotation"), FinalRotation, TEXT("FinalRotation should be readable"))));
		ASSERT_THAT(IsTrue(FinalRotation.Equals(FRotator(10.0f, 20.0f, 30.0f), 0.1f), TEXT("Final rotation should match set transform")));

		FVector FinalScale;
		ASSERT_THAT(IsTrue(ReadStructByPath(*TestRunner, Actor, TEXT("FinalScale"), FinalScale, TEXT("FinalScale should be readable"))));
		ASSERT_THAT(IsTrue(FinalScale.Equals(FVector(1.5f, 1.5f, 1.5f), 0.01f), TEXT("Final scale should match set transform")));
	    TestRunner->AddInfo(TEXT("Retained SceneComponent: SceneComponentCompleteTransform originalAssertions=8 originalScripts=1"));
	}

};

TEST_CASE("AngelscriptBind.Game.SceneComponents.SceneComponentWorldTransform", "[Game][SceneComponents]")
{
	FBindFixture_RuntimeSceneComponentCoverageTests_SceneComponents_0 FixtureInstance;
	FixtureInstance.SceneComponentWorldTransform();
}
TEST_CASE("AngelscriptBind.Game.SceneComponents.SceneComponentRelativeTransform", "[Game][SceneComponents]")
{
	FBindFixture_RuntimeSceneComponentCoverageTests_SceneComponents_0 FixtureInstance;
	FixtureInstance.SceneComponentRelativeTransform();
}
TEST_CASE("AngelscriptBind.Game.SceneComponents.SceneComponentAttachment", "[Game][SceneComponents]")
{
	FBindFixture_RuntimeSceneComponentCoverageTests_SceneComponents_0 FixtureInstance;
	FixtureInstance.SceneComponentAttachment();
}
TEST_CASE("AngelscriptBind.Game.SceneComponents.SceneComponentAttachmentRules", "[Game][SceneComponents]")
{
	FBindFixture_RuntimeSceneComponentCoverageTests_SceneComponents_0 FixtureInstance;
	FixtureInstance.SceneComponentAttachmentRules();
}
TEST_CASE("AngelscriptBind.Game.SceneComponents.SceneComponentHierarchy", "[Game][SceneComponents]")
{
	FBindFixture_RuntimeSceneComponentCoverageTests_SceneComponents_0 FixtureInstance;
	FixtureInstance.SceneComponentHierarchy();
}
TEST_CASE("AngelscriptBind.Game.SceneComponents.SceneComponentSocketAttachment", "[Game][SceneComponents]")
{
	FBindFixture_RuntimeSceneComponentCoverageTests_SceneComponents_0 FixtureInstance;
	FixtureInstance.SceneComponentSocketAttachment();
}
TEST_CASE("AngelscriptBind.Game.SceneComponents.SceneComponentTags", "[Game][SceneComponents]")
{
	FBindFixture_RuntimeSceneComponentCoverageTests_SceneComponents_0 FixtureInstance;
	FixtureInstance.SceneComponentTags();
}
TEST_CASE("AngelscriptBind.Game.SceneComponents.SceneComponentCompleteTransform", "[Game][SceneComponents]")
{
	FBindFixture_RuntimeSceneComponentCoverageTests_SceneComponents_0 FixtureInstance;
	FixtureInstance.SceneComponentCompleteTransform();
}

}
#endif
