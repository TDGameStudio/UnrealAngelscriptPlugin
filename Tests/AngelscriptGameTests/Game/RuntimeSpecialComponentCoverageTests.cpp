#include "BindTestHarness.h"
#include "Game/HeadlessGameWorld.h"
#include "Runtime/AngelscriptRuntime.h"
#include "Core/AngelscriptEngine.h"
#include "Components/ActorComponent.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Camera/CameraComponent.h"
#include "GameFramework/SpringArmComponent.h"
#include "Components/ArrowComponent.h"
#include "Components/AudioComponent.h"
#include "Components/BoxComponent.h"
#include "Components/SphereComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/InputComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SkeletalMeshComponent.h"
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
namespace AngelscriptRuntimeSpecialComponentTests
{
	struct FSpecialComponentWorldFixture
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
		~FSpecialComponentWorldFixture() { Destroy(); }
	};

    struct FSpecialComponentRuntime
    {
        const FString Id=FGuid::NewGuid().ToString(EGuidFormats::Digits);
        FAngelscriptRuntime Runtime;
        FAutomationTestBase* Test=nullptr;
        bool Start(FAutomationTestBase& InTest,const FString& Source,const TCHAR* Filename)
        {
            Test=&InTest;
            const FString Root=FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("AgentTemp/ue-integration/restored-special-components")/Id);
            if(!Test->TestTrue(TEXT("Write exact retained SpecialComponent disk source"),IFileManager::Get().MakeDirectory(*Root,true)&&FFileHelper::SaveStringToFile(Source,*(Root/Filename))))return false;
            FAngelscriptRuntimeStartupRequest Request{true,true};Request.SourceRoots.Add(Root);Request.ScriptPackageName=TEXT("/Script/ASSpecialComponents_")+Id;
            Runtime.Start(Request);return Test->TestTrue(*Runtime.GetDiagnostic(),Runtime.IsReady());
        }
    };
    static FString ASTEST_AS(const char* Source){return FString(UTF8_TO_TCHAR(Source));}
    UClass* CompileScriptModule(FAutomationTestBase& Test,FSpecialComponentRuntime& Program,FName,const TCHAR* Filename,const FString& Source,const TCHAR* ClassName)
    {return Program.Start(Test,Source,Filename)?Program.Runtime.FindScriptClass(ClassName):nullptr;}
    struct FSpecialActorSpawner
    {
        FSpecialComponentWorldFixture Fixture;
        bool Initialized=false;
        void InitializeGameSubsystems(){Initialized=Fixture.Create();}
    };
    AActor* SpawnScriptActor(FAutomationTestBase& Test,FSpecialActorSpawner& Spawner,UClass* Class)
    {
        if(!Test.TestTrue(TEXT("Real SpecialComponent Game World initialized"),Spawner.Initialized))return nullptr;
        if(!Class||!Class->IsChildOf(AActor::StaticClass()))return nullptr;
        AActor* Actor=Spawner.Fixture.World->SpawnActor<AActor>(Class,FTransform::Identity);
        if(Actor)Test.TestTrue(TEXT("Script Actor belongs to the actual initialized World"),Actor->GetWorld()==Spawner.Fixture.World&&Actor->IsActorInitialized());
        return Actor;
    }
    void BeginPlayActor(FSpecialComponentRuntime& Program,AActor& Actor)
    {
        FAutomationTestBase& Test=*Program.Test;UWorld* World=Actor.GetWorld();
        if(!Test.TestNotNull(TEXT("Actual specialized-component World"),World))return;
        if(!Test.TestFalse(TEXT("World has not begun before native BeginPlay"),World->HasBegunPlay()))return;
        World->BeginPlay();
        bool Good=Test.TestTrue(TEXT("Native World BeginPlay completed"),World->HasBegunPlay());
        Good&=Test.TestTrue(TEXT("Native Actor BeginPlay completed"),Actor.HasActorBegunPlay());
        const auto& Components=Actor.GetComponents();
        Good&=Test.TestTrue(TEXT("Actual owned specialized components exist"),Components.Num()>0);
        for(UActorComponent* Component:Components)
            Good&=Test.TestTrue(TEXT("Native specialized component registered with actual Owner and World"),Component&&Component->IsRegistered()&&Component->GetOwner()==&Actor&&Component->GetWorld()==World);
        if(USceneComponent* Root=Actor.GetRootComponent())
            Good&=Test.TestTrue(TEXT("Native scene root, when present, registered with actual Owner and World"),Root->IsRegistered()&&Root->GetOwner()==&Actor&&Root->GetWorld()==World);
        Good&=Test.TestNull(TEXT("Native specialized BeginPlay leaves no ambient Engine"),FAngelscriptEngine::TryGetCurrentEngine());
        if(Good)Test.AddInfo(TEXT("SpecialComponent native lifecycle: realWorld=1 nativeWorldBeginPlay=1 actorBegunPlay=1 nativeComponentsRegistered=1 nativeOwnerAndWorld=1 rootWhenPresentRegistered=1 ambientEngine=0"));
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


    template<typename StructType>
    bool GetStructByPath(FAutomationTestBase& Test,UObject* Object,FStringView Path,StructType& Value)
    {return ReadStructByPath(Test,Object,Path,Value,*FString(Path));}

struct FBindFixture_RuntimeSpecialComponentCoverageTests_SpecialComponents_0 : ::AngelscriptBindTest::FBindTestFixtureBase
{
	using SpecialComponents = FBindFixture_RuntimeSpecialComponentCoverageTests_SpecialComponents_0;

void StaticMeshComponent()
	{
		FSpecialComponentRuntime Engine;

		static const FName ModuleName(TEXT("ASCoverageSpecial_StaticMesh"));

		UClass* ScriptClass = CompileScriptModule(
			*TestRunner,
			Engine,
			ModuleName,
			TEXT("ASCoverageSpecialStaticMesh.as"),
			ASTEST_AS(R"AS(
			UCLASS()
			class ACoverageSpecialStaticMeshActor : AActor
			{
				UPROPERTY(DefaultComponent, RootComponent)
				UStaticMeshComponent MeshComp;

				UPROPERTY()
				bool MeshWasNull = true;

				UPROPERTY()
				int MaterialCount = 0;

				UFUNCTION(BlueprintOverride)
				void BeginPlay()
				{
					// Get material count
					MaterialCount = MeshComp.GetNumMaterials();
				}
			}
			)AS"),
			TEXT("ACoverageSpecialStaticMeshActor"));

		ASSERT_THAT(IsNotNull(ScriptClass, TEXT("Special static mesh actor should compile")));
		if (ScriptClass == nullptr)
		{
			return;
		}

		FSpecialActorSpawner Spawner;
		Spawner.InitializeGameSubsystems();
		AActor* Actor = SpawnScriptActor(*TestRunner, Spawner, ScriptClass);
		ASSERT_THAT(IsNotNull(Actor, TEXT("Special static mesh actor should spawn")));
		if (Actor == nullptr)
		{
			return;
		}
		BeginPlayActor(Engine, *Actor);

		ASSERT_THAT(IsTrue(VerifyByPath<FIntProperty, int32>(*TestRunner, Actor, TEXT("MaterialCount"), 0, TEXT("Material count should be 0"))));
		UStaticMeshComponent* MeshComponent = Actor->FindComponentByClass<UStaticMeshComponent>();
		ASSERT_THAT(IsNotNull(MeshComponent, TEXT("Special static mesh actor should own a static mesh component")));
		if (MeshComponent == nullptr)
		{
			return;
		}
		ASSERT_THAT(IsNull(MeshComponent->GetStaticMesh(), TEXT("Mesh should be null initially")));
	    TestRunner->AddInfo(TEXT("Retained SpecialComponent: StaticMeshComponent originalAssertions=5 originalScripts=1"));
	}

void CharacterMovementComponent()
	{
		FSpecialComponentRuntime Engine;

		static const FName ModuleName(TEXT("ASCoverageSpecial_CharacterMovement"));

		UClass* ScriptClass = CompileScriptModule(
			*TestRunner,
			Engine,
			ModuleName,
			TEXT("ASCoverageSpecialCharacterMovement.as"),
			ASTEST_AS(R"AS(
			UCLASS()
			class ACoverageSpecialCharacterMovementActor : AActor
			{
				UPROPERTY(DefaultComponent)
				UCharacterMovementComponent MovementComp;

				UPROPERTY()
				float InitialMaxWalkSpeed = 0.0f;

				UPROPERTY()
				float NewMaxWalkSpeed = 0.0f;

				UPROPERTY()
				float InitialJumpVelocity = 0.0f;

				UPROPERTY()
				float NewJumpVelocity = 0.0f;

				UPROPERTY()
				float InitialGravityScale = 0.0f;

				UPROPERTY()
				float NewGravityScale = 0.0f;

				UFUNCTION(BlueprintOverride)
				void BeginPlay()
				{
					if (MovementComp != nullptr)
					{
						// Read initial values
						InitialMaxWalkSpeed = MovementComp.MaxWalkSpeed;
						InitialJumpVelocity = MovementComp.JumpZVelocity;
						InitialGravityScale = MovementComp.GravityScale;

						// Set new values
						MovementComp.MaxWalkSpeed = 800.0f;
						MovementComp.JumpZVelocity = 500.0f;
						MovementComp.GravityScale = 1.5f;

						// Read back
						NewMaxWalkSpeed = MovementComp.MaxWalkSpeed;
						NewJumpVelocity = MovementComp.JumpZVelocity;
						NewGravityScale = MovementComp.GravityScale;
					}
				}
			}
			)AS"),
			TEXT("ACoverageSpecialCharacterMovementActor"));

		ASSERT_THAT(IsNotNull(ScriptClass, TEXT("Special character movement actor should compile")));
		if (ScriptClass == nullptr)
		{
			return;
		}

		FSpecialActorSpawner Spawner;
		Spawner.InitializeGameSubsystems();
		AActor* Actor = SpawnScriptActor(*TestRunner, Spawner, ScriptClass);
		ASSERT_THAT(IsNotNull(Actor, TEXT("Special character movement actor should spawn")));
		if (Actor == nullptr)
		{
			return;
		}
		BeginPlayActor(Engine, *Actor);

		double NewMaxWalkSpeed = 0.0;
		ASSERT_THAT(IsTrue(GetByPath<FDoubleProperty, double>(*TestRunner, Actor, TEXT("NewMaxWalkSpeed"), NewMaxWalkSpeed)));
		ASSERT_THAT(IsTrue(FMath::IsNearlyEqual(NewMaxWalkSpeed, 800.0, 0.01), TEXT("MaxWalkSpeed should be set to 800")));

		double NewJumpVelocity = 0.0;
		ASSERT_THAT(IsTrue(GetByPath<FDoubleProperty, double>(*TestRunner, Actor, TEXT("NewJumpVelocity"), NewJumpVelocity)));
		ASSERT_THAT(IsTrue(FMath::IsNearlyEqual(NewJumpVelocity, 500.0, 0.01), TEXT("JumpZVelocity should be set to 500")));

		double NewGravityScale = 0.0;
		ASSERT_THAT(IsTrue(GetByPath<FDoubleProperty, double>(*TestRunner, Actor, TEXT("NewGravityScale"), NewGravityScale)));
		ASSERT_THAT(IsTrue(FMath::IsNearlyEqual(NewGravityScale, 1.5, 0.01), TEXT("GravityScale should be set to 1.5")));
	    TestRunner->AddInfo(TEXT("Retained SpecialComponent: CharacterMovementComponent originalAssertions=8 originalScripts=1"));
	}

void CameraComponent()
	{
		FSpecialComponentRuntime Engine;

		static const FName ModuleName(TEXT("ASCoverageSpecial_Camera"));

		UClass* ScriptClass = CompileScriptModule(
			*TestRunner,
			Engine,
			ModuleName,
			TEXT("ASCoverageSpecialCamera.as"),
			ASTEST_AS(R"AS(
			UCLASS()
			class ACoverageSpecialCameraActor : AActor
			{
				UPROPERTY(DefaultComponent, RootComponent)
				USceneComponent Root;

				UPROPERTY(DefaultComponent, Attach=Root)
				UCameraComponent CameraComp;

				UPROPERTY()
				float InitialFOV = 0.0f;

				UPROPERTY()
				float NewFOV = 0.0f;

				UPROPERTY()
				bool FieldOfViewSet = false;

				UFUNCTION(BlueprintOverride)
				void BeginPlay()
				{
					if (CameraComp != nullptr)
					{
						InitialFOV = CameraComp.FieldOfView;

						CameraComp.FieldOfView = 120.0f;

						NewFOV = CameraComp.FieldOfView;
						FieldOfViewSet = NewFOV > 119.0f;
					}
				}
			}
			)AS"),
			TEXT("ACoverageSpecialCameraActor"));

		ASSERT_THAT(IsNotNull(ScriptClass, TEXT("Special camera actor should compile")));
		if (ScriptClass == nullptr)
		{
			return;
		}

		FSpecialActorSpawner Spawner;
		Spawner.InitializeGameSubsystems();
		AActor* Actor = SpawnScriptActor(*TestRunner, Spawner, ScriptClass);
		ASSERT_THAT(IsNotNull(Actor, TEXT("Special camera actor should spawn")));
		if (Actor == nullptr)
		{
			return;
		}
		BeginPlayActor(Engine, *Actor);

		double NewFOV = 0.0;
		ASSERT_THAT(IsTrue(GetByPath<FDoubleProperty, double>(*TestRunner, Actor, TEXT("NewFOV"), NewFOV)));
		ASSERT_THAT(IsTrue(FMath::IsNearlyEqual(NewFOV, 120.0, 0.01), TEXT("FOV should be set to 120")));

		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("FieldOfViewSet"), true, TEXT("Camera FOV should be writable from AS"))));
	    TestRunner->AddInfo(TEXT("Retained SpecialComponent: CameraComponent originalAssertions=5 originalScripts=1"));
	}

void SpringArmComponent()
	{
		FSpecialComponentRuntime Engine;

		static const FName ModuleName(TEXT("ASCoverageSpecial_SpringArm"));

		UClass* ScriptClass = CompileScriptModule(
			*TestRunner,
			Engine,
			ModuleName,
			TEXT("ASCoverageSpecialSpringArm.as"),
			ASTEST_AS(R"AS(
			UCLASS()
			class ACoverageSpecialSpringArmActor : AActor
			{
				UPROPERTY(DefaultComponent, RootComponent)
				USceneComponent Root;

				UPROPERTY(DefaultComponent, Attach=Root)
				USpringArmComponent SpringArmComp;

				UPROPERTY()
				float InitialArmLength = 0.0f;

				UPROPERTY()
				float NewArmLength = 0.0f;

				UPROPERTY()
				float CameraLagSpeed = 0.0f;

				UFUNCTION(BlueprintOverride)
				void BeginPlay()
				{
					if (SpringArmComp != nullptr)
					{
						InitialArmLength = SpringArmComp.TargetArmLength;

						SpringArmComp.TargetArmLength = 500.0f;
						SpringArmComp.CameraLagSpeed = 8.0f;

						NewArmLength = SpringArmComp.TargetArmLength;
						CameraLagSpeed = SpringArmComp.CameraLagSpeed;
					}
				}
			}
			)AS"),
			TEXT("ACoverageSpecialSpringArmActor"));

		ASSERT_THAT(IsNotNull(ScriptClass, TEXT("Special spring arm actor should compile")));
		if (ScriptClass == nullptr)
		{
			return;
		}

		FSpecialActorSpawner Spawner;
		Spawner.InitializeGameSubsystems();
		AActor* Actor = SpawnScriptActor(*TestRunner, Spawner, ScriptClass);
		ASSERT_THAT(IsNotNull(Actor, TEXT("Special spring arm actor should spawn")));
		if (Actor == nullptr)
		{
			return;
		}
		BeginPlayActor(Engine, *Actor);

		double NewArmLength = 0.0;
		ASSERT_THAT(IsTrue(GetByPath<FDoubleProperty, double>(*TestRunner, Actor, TEXT("NewArmLength"), NewArmLength)));
		ASSERT_THAT(IsTrue(FMath::IsNearlyEqual(NewArmLength, 500.0, 0.01), TEXT("Arm length should be set to 500")));

		double CameraLagSpeed = 0.0;
		ASSERT_THAT(IsTrue(GetByPath<FDoubleProperty, double>(*TestRunner, Actor, TEXT("CameraLagSpeed"), CameraLagSpeed)));
		ASSERT_THAT(IsTrue(FMath::IsNearlyEqual(CameraLagSpeed, 8.0, 0.01), TEXT("Camera lag speed should be set to 8")));
	    TestRunner->AddInfo(TEXT("Retained SpecialComponent: SpringArmComponent originalAssertions=6 originalScripts=1"));
	}

void BoxComponent()
	{
		FSpecialComponentRuntime Engine;

		static const FName ModuleName(TEXT("ASCoverageSpecial_Box"));

		UClass* ScriptClass = CompileScriptModule(
			*TestRunner,
			Engine,
			ModuleName,
			TEXT("ASCoverageSpecialBox.as"),
			ASTEST_AS(R"AS(
			UCLASS()
			class ACoverageSpecialBoxActor : AActor
			{
				UPROPERTY(DefaultComponent, RootComponent)
				UBoxComponent BoxComp;

				UPROPERTY()
				FVector InitialExtent;

				UPROPERTY()
				FVector NewExtent;

				UFUNCTION(BlueprintOverride)
				void BeginPlay()
				{
					InitialExtent = BoxComp.GetUnscaledBoxExtent();

					BoxComp.SetBoxExtent(FVector(100.0f, 200.0f, 300.0f));

					NewExtent = BoxComp.GetUnscaledBoxExtent();
				}
			}
			)AS"),
			TEXT("ACoverageSpecialBoxActor"));

		ASSERT_THAT(IsNotNull(ScriptClass, TEXT("Special box actor should compile")));
		if (ScriptClass == nullptr)
		{
			return;
		}

		FSpecialActorSpawner Spawner;
		Spawner.InitializeGameSubsystems();
		AActor* Actor = SpawnScriptActor(*TestRunner, Spawner, ScriptClass);
		ASSERT_THAT(IsNotNull(Actor, TEXT("Special box actor should spawn")));
		if (Actor == nullptr)
		{
			return;
		}
		BeginPlayActor(Engine, *Actor);

		FVector NewExtent;
		ASSERT_THAT(IsTrue(GetStructByPath<FVector>(*TestRunner, Actor, TEXT("NewExtent"), NewExtent)));
		ASSERT_THAT(IsTrue(NewExtent.Equals(FVector(100.0f, 200.0f, 300.0f), 0.01f), TEXT("Box extent should be set correctly")));
	    TestRunner->AddInfo(TEXT("Retained SpecialComponent: BoxComponent originalAssertions=4 originalScripts=1"));
	}

void SphereComponent()
	{
		FSpecialComponentRuntime Engine;

		static const FName ModuleName(TEXT("ASCoverageSpecial_Sphere"));

		UClass* ScriptClass = CompileScriptModule(
			*TestRunner,
			Engine,
			ModuleName,
			TEXT("ASCoverageSpecialSphere.as"),
			ASTEST_AS(R"AS(
			UCLASS()
			class ACoverageSpecialSphereActor : AActor
			{
				UPROPERTY(DefaultComponent, RootComponent)
				USphereComponent SphereComp;

				UPROPERTY()
				float InitialRadius = 0.0f;

				UPROPERTY()
				float NewRadius = 0.0f;

				UFUNCTION(BlueprintOverride)
				void BeginPlay()
				{
					InitialRadius = SphereComp.GetUnscaledSphereRadius();

					SphereComp.SetSphereRadius(150.0f);

					NewRadius = SphereComp.GetUnscaledSphereRadius();
				}
			}
			)AS"),
			TEXT("ACoverageSpecialSphereActor"));

		ASSERT_THAT(IsNotNull(ScriptClass, TEXT("Special sphere actor should compile")));
		if (ScriptClass == nullptr)
		{
			return;
		}

		FSpecialActorSpawner Spawner;
		Spawner.InitializeGameSubsystems();
		AActor* Actor = SpawnScriptActor(*TestRunner, Spawner, ScriptClass);
		ASSERT_THAT(IsNotNull(Actor, TEXT("Special sphere actor should spawn")));
		if (Actor == nullptr)
		{
			return;
		}
		BeginPlayActor(Engine, *Actor);

		double NewRadius = 0.0;
		ASSERT_THAT(IsTrue(GetByPath<FDoubleProperty, double>(*TestRunner, Actor, TEXT("NewRadius"), NewRadius)));
		ASSERT_THAT(IsTrue(FMath::IsNearlyEqual(NewRadius, 150.0, 0.01), TEXT("Sphere radius should be set to 150")));
	    TestRunner->AddInfo(TEXT("Retained SpecialComponent: SphereComponent originalAssertions=4 originalScripts=1"));
	}

void CapsuleComponent()
	{
		FSpecialComponentRuntime Engine;

		static const FName ModuleName(TEXT("ASCoverageSpecial_Capsule"));

		UClass* ScriptClass = CompileScriptModule(
			*TestRunner,
			Engine,
			ModuleName,
			TEXT("ASCoverageSpecialCapsule.as"),
			ASTEST_AS(R"AS(
			UCLASS()
			class ACoverageSpecialCapsuleActor : AActor
			{
				UPROPERTY(DefaultComponent, RootComponent)
				UCapsuleComponent CapsuleComp;

				UPROPERTY()
				float InitialRadius = 0.0f;

				UPROPERTY()
				float InitialHalfHeight = 0.0f;

				UPROPERTY()
				float NewRadius = 0.0f;

				UPROPERTY()
				float NewHalfHeight = 0.0f;

				UFUNCTION(BlueprintOverride)
				void BeginPlay()
				{
					InitialRadius = CapsuleComp.GetUnscaledCapsuleRadius();
					InitialHalfHeight = CapsuleComp.GetUnscaledCapsuleHalfHeight();

					CapsuleComp.SetCapsuleSize(50.0f, 100.0f);

					NewRadius = CapsuleComp.GetUnscaledCapsuleRadius();
					NewHalfHeight = CapsuleComp.GetUnscaledCapsuleHalfHeight();
				}
			}
			)AS"),
			TEXT("ACoverageSpecialCapsuleActor"));

		ASSERT_THAT(IsNotNull(ScriptClass, TEXT("Special capsule actor should compile")));
		if (ScriptClass == nullptr)
		{
			return;
		}

		FSpecialActorSpawner Spawner;
		Spawner.InitializeGameSubsystems();
		AActor* Actor = SpawnScriptActor(*TestRunner, Spawner, ScriptClass);
		ASSERT_THAT(IsNotNull(Actor, TEXT("Special capsule actor should spawn")));
		if (Actor == nullptr)
		{
			return;
		}
		BeginPlayActor(Engine, *Actor);

		double NewRadius = 0.0;
		ASSERT_THAT(IsTrue(GetByPath<FDoubleProperty, double>(*TestRunner, Actor, TEXT("NewRadius"), NewRadius)));
		ASSERT_THAT(IsTrue(FMath::IsNearlyEqual(NewRadius, 50.0, 0.01), TEXT("Capsule radius should be set to 50")));

		double NewHalfHeight = 0.0;
		ASSERT_THAT(IsTrue(GetByPath<FDoubleProperty, double>(*TestRunner, Actor, TEXT("NewHalfHeight"), NewHalfHeight)));
		ASSERT_THAT(IsTrue(FMath::IsNearlyEqual(NewHalfHeight, 100.0, 0.01), TEXT("Capsule half height should be set to 100")));
	    TestRunner->AddInfo(TEXT("Retained SpecialComponent: CapsuleComponent originalAssertions=6 originalScripts=1"));
	}

void CustomScriptSceneComponent()
	{
		FSpecialComponentRuntime Engine;

		static const FName ModuleName(TEXT("ASCoverageSpecial_CustomScene"));

		UClass* ScriptClass = CompileScriptModule(
			*TestRunner,
			Engine,
			ModuleName,
			TEXT("ASCoverageSpecialCustomScene.as"),
			ASTEST_AS(R"AS(
			UCLASS()
			class UCustomSceneComponent : USceneComponent
			{
				UPROPERTY()
				float CustomRadius = 100.0f;

				UPROPERTY()
				FLinearColor CustomColor = FLinearColor::Red;

				UFUNCTION()
				float GetArea()
				{
					return 3.14159f * CustomRadius * CustomRadius;
				}
			}

			UCLASS()
			class ACoverageSpecialCustomSceneActor : AActor
			{
				UPROPERTY(DefaultComponent, RootComponent)
				UCustomSceneComponent CustomComp;

				UPROPERTY()
				float RetrievedRadius = 0.0f;

				UPROPERTY()
				FLinearColor RetrievedColor;

				UPROPERTY()
				float CalculatedArea = 0.0f;

				UPROPERTY()
				bool CustomComponentValid = false;

				UFUNCTION(BlueprintOverride)
				void BeginPlay()
				{
					if (CustomComp != nullptr)
					{
						CustomComponentValid = true;
						RetrievedRadius = CustomComp.CustomRadius;
						RetrievedColor = CustomComp.CustomColor;
						CalculatedArea = CustomComp.GetArea();
					}
				}
			}
			)AS"),
			TEXT("ACoverageSpecialCustomSceneActor"));

		ASSERT_THAT(IsNotNull(ScriptClass, TEXT("Special custom scene actor should compile")));
		if (ScriptClass == nullptr)
		{
			return;
		}

		FSpecialActorSpawner Spawner;
		Spawner.InitializeGameSubsystems();
		AActor* Actor = SpawnScriptActor(*TestRunner, Spawner, ScriptClass);
		ASSERT_THAT(IsNotNull(Actor, TEXT("Special custom scene actor should spawn")));
		if (Actor == nullptr)
		{
			return;
		}
		BeginPlayActor(Engine, *Actor);

		double RetrievedRadius = 0.0;
		ASSERT_THAT(IsTrue(GetByPath<FDoubleProperty, double>(*TestRunner, Actor, TEXT("RetrievedRadius"), RetrievedRadius)));
		ASSERT_THAT(IsTrue(FMath::IsNearlyEqual(RetrievedRadius, 100.0, 0.01), TEXT("Custom radius should be 100")));

		FLinearColor RetrievedColor;
		ASSERT_THAT(IsTrue(GetStructByPath<FLinearColor>(*TestRunner, Actor, TEXT("RetrievedColor"), RetrievedColor)));
		ASSERT_THAT(IsTrue(RetrievedColor.Equals(FLinearColor::Red, 0.01f), TEXT("Custom color should be red")));

		double CalculatedArea = 0.0;
		ASSERT_THAT(IsTrue(GetByPath<FDoubleProperty, double>(*TestRunner, Actor, TEXT("CalculatedArea"), CalculatedArea)));
		ASSERT_THAT(IsTrue(FMath::IsNearlyEqual(CalculatedArea, 31415.9, 1.0), TEXT("Calculated area should be correct")));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("CustomComponentValid"), true, TEXT("Script-derived scene component should be usable from AS"))));
	    TestRunner->AddInfo(TEXT("Retained SpecialComponent: CustomScriptSceneComponent originalAssertions=9 originalScripts=1"));
	}

void MultipleShapeComponents()
	{
		FSpecialComponentRuntime Engine;

		static const FName ModuleName(TEXT("ASCoverageSpecial_MultipleShapes"));

		UClass* ScriptClass = CompileScriptModule(
			*TestRunner,
			Engine,
			ModuleName,
			TEXT("ASCoverageSpecialMultipleShapes.as"),
			ASTEST_AS(R"AS(
			UCLASS()
			class ACoverageSpecialMultipleShapesActor : AActor
			{
				UPROPERTY(DefaultComponent, RootComponent)
				UCapsuleComponent CapsuleComp;

				UPROPERTY(DefaultComponent, Attach=CapsuleComp)
				UBoxComponent BoxComp;

				UPROPERTY(DefaultComponent, Attach=CapsuleComp)
				USphereComponent SphereComp;

				UPROPERTY()
				bool AllComponentsValid = false;

				UPROPERTY()
				int ShapeComponentCount = 0;

				UFUNCTION(BlueprintOverride)
				void BeginPlay()
				{
					AllComponentsValid = (CapsuleComp != nullptr && BoxComp != nullptr && SphereComp != nullptr);

					// Set sizes
					CapsuleComp.SetCapsuleSize(40.0f, 90.0f);
					BoxComp.SetBoxExtent(FVector(50.0f, 50.0f, 50.0f));
					SphereComp.SetSphereRadius(30.0f);

					// Count shape components
					TArray<UShapeComponent> ShapeComps;
					GetComponentsByClass(UShapeComponent::StaticClass(), ShapeComps);
					ShapeComponentCount = ShapeComps.Num();
				}
			}
			)AS"),
			TEXT("ACoverageSpecialMultipleShapesActor"));

		ASSERT_THAT(IsNotNull(ScriptClass, TEXT("Special multiple shapes actor should compile")));
		if (ScriptClass == nullptr)
		{
			return;
		}

		FSpecialActorSpawner Spawner;
		Spawner.InitializeGameSubsystems();
		AActor* Actor = SpawnScriptActor(*TestRunner, Spawner, ScriptClass);
		ASSERT_THAT(IsNotNull(Actor, TEXT("Special multiple shapes actor should spawn")));
		if (Actor == nullptr)
		{
			return;
		}
		BeginPlayActor(Engine, *Actor);

		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("AllComponentsValid"), true, TEXT("All shape components should be valid"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FIntProperty, int32>(*TestRunner, Actor, TEXT("ShapeComponentCount"), 3, TEXT("Should have 3 shape components"))));
	    TestRunner->AddInfo(TEXT("Retained SpecialComponent: MultipleShapeComponents originalAssertions=4 originalScripts=1"));
	}

void AdditionalDefaultComponentTypes()
	{
		FSpecialComponentRuntime Engine;

		static const FName ModuleName(TEXT("ASCoverageSpecial_AdditionalTypes"));

		UClass* ScriptClass = CompileScriptModule(
			*TestRunner,
			Engine,
			ModuleName,
			TEXT("ASCoverageSpecialAdditionalTypes.as"),
			ASTEST_AS(R"AS(
			UCLASS()
			class ACoverageSpecialAdditionalTypesActor : AActor
			{
				UPROPERTY(DefaultComponent, RootComponent)
				USceneComponent Root;

				UPROPERTY(DefaultComponent, Attach=Root)
				UArrowComponent Arrow;

				UPROPERTY(DefaultComponent, Attach=Root)
				UAudioComponent Audio;

				UPROPERTY(DefaultComponent)
				UInputComponent Input;

				UPROPERTY(DefaultComponent, Attach=Root)
				UPointLightComponent PointLight;

				UPROPERTY(DefaultComponent, Attach=Root)
				USkeletalMeshComponent SkeletalMesh;

				UPROPERTY()
				bool ArrowValid = false;

				UPROPERTY()
				bool AudioValid = false;

				UPROPERTY()
				bool InputValid = false;

				UPROPERTY()
				bool PointLightValid = false;

				UPROPERTY()
				bool SkeletalMeshValid = false;

				UPROPERTY()
				bool SceneTypesAttached = false;

				UFUNCTION(BlueprintOverride)
				void BeginPlay()
				{
					ArrowValid = Arrow != nullptr;
					AudioValid = Audio != nullptr;
					InputValid = Input != nullptr;
					PointLightValid = PointLight != nullptr;
					SkeletalMeshValid = SkeletalMesh != nullptr;

					if (Arrow != nullptr && Audio != nullptr && PointLight != nullptr && SkeletalMesh != nullptr)
					{
						SceneTypesAttached =
							Arrow.GetAttachParent() == Root
							&& Audio.GetAttachParent() == Root
							&& PointLight.GetAttachParent() == Root
							&& SkeletalMesh.GetAttachParent() == Root;
					}
				}
			}
			)AS"),
			TEXT("ACoverageSpecialAdditionalTypesActor"));
		ASSERT_THAT(IsNotNull(ScriptClass, TEXT("Special additional component types actor should compile")));
		if (ScriptClass == nullptr)
		{
			return;
		}

		const FObjectProperty* ArrowProperty = FindFProperty<FObjectProperty>(ScriptClass, TEXT("Arrow"));
		const FObjectProperty* AudioProperty = FindFProperty<FObjectProperty>(ScriptClass, TEXT("Audio"));
		const FObjectProperty* InputProperty = FindFProperty<FObjectProperty>(ScriptClass, TEXT("Input"));
		const FObjectProperty* PointLightProperty = FindFProperty<FObjectProperty>(ScriptClass, TEXT("PointLight"));
		const FObjectProperty* SkeletalMeshProperty = FindFProperty<FObjectProperty>(ScriptClass, TEXT("SkeletalMesh"));
		ASSERT_THAT(IsNotNull(ArrowProperty, TEXT("Arrow component property should exist")));
		ASSERT_THAT(IsNotNull(AudioProperty, TEXT("Audio component property should exist")));
		ASSERT_THAT(IsNotNull(InputProperty, TEXT("Input component property should exist")));
		ASSERT_THAT(IsNotNull(PointLightProperty, TEXT("PointLight component property should exist")));
		ASSERT_THAT(IsNotNull(SkeletalMeshProperty, TEXT("SkeletalMesh component property should exist")));
		if (ArrowProperty == nullptr || AudioProperty == nullptr || InputProperty == nullptr || PointLightProperty == nullptr || SkeletalMeshProperty == nullptr)
		{
			return;
		}
		ASSERT_THAT(IsTrue(ArrowProperty->PropertyClass->IsChildOf(UArrowComponent::StaticClass()), TEXT("Arrow property should use UArrowComponent")));
		ASSERT_THAT(IsTrue(AudioProperty->PropertyClass->IsChildOf(UAudioComponent::StaticClass()), TEXT("Audio property should use UAudioComponent")));
		ASSERT_THAT(IsTrue(InputProperty->PropertyClass->IsChildOf(UInputComponent::StaticClass()), TEXT("Input property should use UInputComponent")));
		ASSERT_THAT(IsTrue(PointLightProperty->PropertyClass->IsChildOf(UPointLightComponent::StaticClass()), TEXT("PointLight property should use UPointLightComponent")));
		ASSERT_THAT(IsTrue(SkeletalMeshProperty->PropertyClass->IsChildOf(USkeletalMeshComponent::StaticClass()), TEXT("SkeletalMesh property should use USkeletalMeshComponent")));

		FSpecialActorSpawner Spawner;
		Spawner.InitializeGameSubsystems();
		AActor* Actor = SpawnScriptActor(*TestRunner, Spawner, ScriptClass);
		ASSERT_THAT(IsNotNull(Actor, TEXT("Special additional component types actor should spawn")));
		if (Actor == nullptr)
		{
			return;
		}
		BeginPlayActor(Engine, *Actor);

		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("ArrowValid"), true, TEXT("UArrowComponent DefaultComponent should be created"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("AudioValid"), true, TEXT("UAudioComponent DefaultComponent should be created"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("InputValid"), true, TEXT("UInputComponent DefaultComponent should be created"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("PointLightValid"), true, TEXT("UPointLightComponent DefaultComponent should be created"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("SkeletalMeshValid"), true, TEXT("USkeletalMeshComponent DefaultComponent should be created"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("SceneTypesAttached"), true, TEXT("Scene default component types should attach to Root"))));
	    TestRunner->AddInfo(TEXT("Retained SpecialComponent: AdditionalDefaultComponentTypes originalAssertions=18 originalScripts=1"));
	}

void SpecialComponentOperations()
	{
		FSpecialComponentRuntime Engine;

		static const FName ModuleName(TEXT("ASCoverageSpecial_ComponentOperations"));

		UClass* ScriptClass = CompileScriptModule(
			*TestRunner,
			Engine,
			ModuleName,
			TEXT("ASCoverageSpecialComponentOperations.as"),
			ASTEST_AS(R"AS(
			UCLASS()
			class ACoverageSpecialComponentOperationsActor : AActor
			{
				UPROPERTY(DefaultComponent, RootComponent)
				USceneComponent Root;

				UPROPERTY(DefaultComponent, Attach=Root)
				UArrowComponent Arrow;

				UPROPERTY(DefaultComponent, Attach=Root)
				UAudioComponent Audio;

				UPROPERTY(DefaultComponent)
				UInputComponent Input;

				UPROPERTY()
				UArrowComponent RuntimeArrow;

				UPROPERTY()
				bool FoundAudioByClass = false;

				UPROPERTY()
				int TaggedSpecialComponentCount = 0;

				UPROPERTY()
				bool ArrowHasTag = false;

				UPROPERTY()
				bool AudioOwnerMatched = false;

				UPROPERTY()
				bool InputOwnerMatched = false;

				UPROPERTY()
				bool AudioWorldMatched = false;

				UPROPERTY()
				bool RuntimeArrowCreated = false;

				UPROPERTY()
				bool RuntimeArrowActivated = false;

				UPROPERTY()
				bool RuntimeArrowDeactivated = false;

				UPROPERTY()
				bool RuntimeArrowDestroyed = false;

				UFUNCTION(BlueprintOverride)
				void BeginPlay()
				{
					if (Arrow != nullptr)
					{
						Arrow.ComponentTags.Add(n"SpecialCoverage");
						ArrowHasTag = Arrow.ComponentHasTag(n"SpecialCoverage");
					}

					if (Audio != nullptr)
					{
						Audio.ComponentTags.Add(n"SpecialCoverage");
						Audio.SetVolumeMultiplier(0.25f);
						Audio.Stop();
						AudioOwnerMatched = Audio.GetOwner() == this;
						AudioWorldMatched = Audio.GetWorld() == GetWorld();
					}

					if (Input != nullptr)
					{
						Input.ComponentTags.Add(n"SpecialCoverage");
						InputOwnerMatched = Input.GetOwner() == this;
					}

					FoundAudioByClass = Cast<UAudioComponent>(GetComponentByClass(UAudioComponent::StaticClass())) == Audio;

					TArray<UActorComponent> TaggedComponents = GetComponentsByTag(UActorComponent::StaticClass(), n"SpecialCoverage");
					TaggedSpecialComponentCount = TaggedComponents.Num();

					RuntimeArrow = Cast<UArrowComponent>(NewObject(this, UArrowComponent::StaticClass(), n"RuntimeArrow", true));
					RuntimeArrowCreated = RuntimeArrow != nullptr;
					if (RuntimeArrow == nullptr)
					{
						return;
					}

					RuntimeArrow.AttachToComponent(Root, NAME_None, EAttachmentRule::KeepRelative, EAttachmentRule::KeepRelative, EAttachmentRule::KeepRelative, false);

					RuntimeArrow.Activate(true);
					RuntimeArrowActivated = RuntimeArrow.IsActive();

					RuntimeArrow.Deactivate();
					RuntimeArrowDeactivated = !RuntimeArrow.IsActive();

					RuntimeArrow.DestroyComponent();
					RuntimeArrowDestroyed = RuntimeArrow.IsBeingDestroyed();
				}
			}
			)AS"),
			TEXT("ACoverageSpecialComponentOperationsActor"));
		ASSERT_THAT(IsNotNull(ScriptClass, TEXT("Special component operations actor should compile")));
		if (ScriptClass == nullptr)
		{
			return;
		}

		FSpecialActorSpawner Spawner;
		Spawner.InitializeGameSubsystems();
		AActor* Actor = SpawnScriptActor(*TestRunner, Spawner, ScriptClass);
		ASSERT_THAT(IsNotNull(Actor, TEXT("Special component operations actor should spawn")));
		if (Actor == nullptr)
		{
			return;
		}
		BeginPlayActor(Engine, *Actor);

		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("FoundAudioByClass"), true, TEXT("GetComponentByClass should find UAudioComponent"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FIntProperty, int32>(*TestRunner, Actor, TEXT("TaggedSpecialComponentCount"), 3, TEXT("GetComponentsByTag should find tagged Arrow, Audio, and Input components"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("ArrowHasTag"), true, TEXT("ComponentHasTag should detect the Arrow tag"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("AudioOwnerMatched"), true, TEXT("Audio GetOwner should return the owning actor"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("InputOwnerMatched"), true, TEXT("Input GetOwner should return the owning actor"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("AudioWorldMatched"), true, TEXT("Audio GetWorld should match the actor world"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("RuntimeArrowCreated"), true, TEXT("NewObject should create a runtime UArrowComponent"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("RuntimeArrowActivated"), true, TEXT("Activate should mark runtime UArrowComponent active"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("RuntimeArrowDeactivated"), true, TEXT("Deactivate should mark runtime UArrowComponent inactive"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("RuntimeArrowDestroyed"), true, TEXT("DestroyComponent should mark runtime UArrowComponent as being destroyed"))));

		ASSERT_THAT(IsNotNull(Actor->FindComponentByClass<UArrowComponent>(), TEXT("C++ FindComponentByClass should find UArrowComponent")));
		ASSERT_THAT(IsNotNull(Actor->FindComponentByClass<UInputComponent>(), TEXT("C++ FindComponentByClass should find UInputComponent")));
	    TestRunner->AddInfo(TEXT("Retained SpecialComponent: SpecialComponentOperations originalAssertions=14 originalScripts=1"));
	}

};

TEST_CASE("AngelscriptBind.Game.SpecialComponents.StaticMeshComponent", "[Game][SpecialComponents]")
{
	FBindFixture_RuntimeSpecialComponentCoverageTests_SpecialComponents_0 FixtureInstance;
	FixtureInstance.StaticMeshComponent();
}
TEST_CASE("AngelscriptBind.Game.SpecialComponents.CharacterMovementComponent", "[Game][SpecialComponents]")
{
	FBindFixture_RuntimeSpecialComponentCoverageTests_SpecialComponents_0 FixtureInstance;
	FixtureInstance.CharacterMovementComponent();
}
TEST_CASE("AngelscriptBind.Game.SpecialComponents.CameraComponent", "[Game][SpecialComponents]")
{
	FBindFixture_RuntimeSpecialComponentCoverageTests_SpecialComponents_0 FixtureInstance;
	FixtureInstance.CameraComponent();
}
TEST_CASE("AngelscriptBind.Game.SpecialComponents.SpringArmComponent", "[Game][SpecialComponents]")
{
	FBindFixture_RuntimeSpecialComponentCoverageTests_SpecialComponents_0 FixtureInstance;
	FixtureInstance.SpringArmComponent();
}
TEST_CASE("AngelscriptBind.Game.SpecialComponents.BoxComponent", "[Game][SpecialComponents]")
{
	FBindFixture_RuntimeSpecialComponentCoverageTests_SpecialComponents_0 FixtureInstance;
	FixtureInstance.BoxComponent();
}
TEST_CASE("AngelscriptBind.Game.SpecialComponents.SphereComponent", "[Game][SpecialComponents]")
{
	FBindFixture_RuntimeSpecialComponentCoverageTests_SpecialComponents_0 FixtureInstance;
	FixtureInstance.SphereComponent();
}
TEST_CASE("AngelscriptBind.Game.SpecialComponents.CapsuleComponent", "[Game][SpecialComponents]")
{
	FBindFixture_RuntimeSpecialComponentCoverageTests_SpecialComponents_0 FixtureInstance;
	FixtureInstance.CapsuleComponent();
}
TEST_CASE("AngelscriptBind.Game.SpecialComponents.CustomScriptSceneComponent", "[Game][SpecialComponents]")
{
	FBindFixture_RuntimeSpecialComponentCoverageTests_SpecialComponents_0 FixtureInstance;
	FixtureInstance.CustomScriptSceneComponent();
}
TEST_CASE("AngelscriptBind.Game.SpecialComponents.MultipleShapeComponents", "[Game][SpecialComponents]")
{
	FBindFixture_RuntimeSpecialComponentCoverageTests_SpecialComponents_0 FixtureInstance;
	FixtureInstance.MultipleShapeComponents();
}
TEST_CASE("AngelscriptBind.Game.SpecialComponents.AdditionalDefaultComponentTypes", "[Game][SpecialComponents]")
{
	FBindFixture_RuntimeSpecialComponentCoverageTests_SpecialComponents_0 FixtureInstance;
	FixtureInstance.AdditionalDefaultComponentTypes();
}
TEST_CASE("AngelscriptBind.Game.SpecialComponents.SpecialComponentOperations", "[Game][SpecialComponents]")
{
	FBindFixture_RuntimeSpecialComponentCoverageTests_SpecialComponents_0 FixtureInstance;
	FixtureInstance.SpecialComponentOperations();
}

}
#endif
