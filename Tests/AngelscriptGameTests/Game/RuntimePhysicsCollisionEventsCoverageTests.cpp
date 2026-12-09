#include "BindTestHarness.h"
#include "Game/HeadlessGameWorld.h"
#include "Bindings/RuntimeScriptClassCoverageUtils.h"
#include "Bindings/RuntimeBoundValueTestInvokers.h"
#include "Bindings/RuntimeTestPropertyPaths.h"
#include "Engine/EngineTypes.h"
#include "Components/SphereComponent.h"
#include "Engine/World.h"
#include "Engine/OverlapResult.h"
#include "EngineUtils.h"
#include "GameFramework/Actor.h"
#include "UObject/UObjectGlobals.h"
#if WITH_ANGELSCRIPT_TESTS
namespace PhysicsCollisionEventsCoveragePrivate
{
using namespace ScriptClassCoverageUtils;
using namespace ScriptClassCoverageUtils::AngelscriptFunctionalTestUtils;
using namespace AngelscriptTestPropertyPaths;
struct FFunctionInvoker : AngelscriptBoundValueTest::FBoundValueUFunctionInvoker
{
    FFunctionInvoker(FAutomationTestBase& Test,UObject* Object,FName Name)
        :FBoundValueUFunctionInvoker(Test,Object,*Name.ToString()){}
};
	inline void TickWorld(FAngelscriptEngine& Engine, UWorld& World, float DeltaTime, int32 NumTicks)
	{
		for (int32 TickIndex = 0; TickIndex < NumTicks; ++TickIndex)
		{
			FAngelscriptEngineScope WorldScope(Engine);
			World.Tick(ELevelTick::LEVELTICK_All, DeltaTime);

			for (TActorIterator<AActor> ActorIt(&World); ActorIt; ++ActorIt)
			{
				if (AActor* Actor = *ActorIt)
				{
					FAngelscriptEngineScope ActorScope(Engine, Actor);
					Actor->Tick(DeltaTime);

					TArray<UActorComponent*> Components;
					Actor->GetComponents(Components);
					for (UActorComponent* Component : Components)
					{
						if (Component != nullptr && Component->IsRegistered() && Component->IsComponentTickEnabled())
						{
							FAngelscriptEngineScope ComponentScope(Engine, Component);
							Component->TickComponent(DeltaTime, ELevelTick::LEVELTICK_All, &Component->PrimaryComponentTick);
						}
					}
				}
			}
		}
	}

struct FBindFixture_RuntimePhysicsCollisionEventsCoverageTests_PhysicsCollisionEventsCoverage_0 : ::AngelscriptBindTest::FBindTestFixtureBase
{
	using PhysicsCollisionEventsCoverage = FBindFixture_RuntimePhysicsCollisionEventsCoverageTests_PhysicsCollisionEventsCoverage_0;

	void CollisionEvents()
	{
		FCurrentScriptClassRuntime Fixture(*TestRunner);auto* EnginePtr=Fixture.Start();
        ASSERT_THAT(IsNotNull(EnginePtr));if(!EnginePtr)return;
        FAngelscriptEngine& Engine=*EnginePtr;
		FAngelscriptEngineScope Scope(Engine);

		static const FName ModuleName(TEXT("ASCoveragePhysics_CollisionEvents"));
		ON_SCOPE_EXIT
		{
			Engine.DiscardModule(*ModuleName.ToString());
		};

		UClass* ScriptClass = CompileScriptModule(
			*TestRunner,
			Fixture,
			ModuleName,
			TEXT("ASCoveragePhysicsCollisionEvents.as"),
			ScriptClassCoverageUtils::NormalizeInlineASSource(TEXT(R"AS(
			UCLASS()
			class ACoveragePhysicsCollisionEventsActor : AActor
			{
				UPROPERTY(DefaultComponent, RootComponent)
				USphereComponent Sphere;

				UPROPERTY()
				bool HitEventBound = false;

				UPROPERTY()
				bool OverlapEventBound = false;

				UPROPERTY()
				int HitCount = 0;

				UPROPERTY()
				int OverlapBeginCount = 0;

				UPROPERTY()
				int OverlapEndCount = 0;

				UFUNCTION(BlueprintOverride)
				void BeginPlay()
				{
					// Bind hit event
					Sphere.OnComponentHit.AddUFunction(this, FName("OnHit"));
					HitEventBound = true;

					// Bind overlap events
					Sphere.OnComponentBeginOverlap.AddUFunction(this, FName("OnBeginOverlap"));
					Sphere.OnComponentEndOverlap.AddUFunction(this, FName("OnEndOverlap"));
					OverlapEventBound = true;

					// Enable collision events
					Sphere.SetNotifyRigidBodyCollision(true);
					Sphere.SetGenerateOverlapEvents(true);
				}

				UFUNCTION()
				void OnHit(UPrimitiveComponent HitComp, AActor OtherActor, UPrimitiveComponent OtherComp, FVector NormalImpulse, const FHitResult& Hit)
				{
					HitCount++;
				}

				UFUNCTION()
				void OnBeginOverlap(UPrimitiveComponent OverlappedComp, AActor OtherActor, UPrimitiveComponent OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
				{
					OverlapBeginCount++;
				}

				UFUNCTION()
				void OnEndOverlap(UPrimitiveComponent OverlappedComp, AActor OtherActor, UPrimitiveComponent OtherComp, int32 OtherBodyIndex)
				{
					OverlapEndCount++;
				}
			}
			)AS")),
			TEXT("ACoveragePhysicsCollisionEventsActor"));

		ASSERT_THAT(IsNotNull(ScriptClass, TEXT("Collision events actor should compile")));
		if (ScriptClass == nullptr)
		{
			return;
		}

		FActorTestSpawner Spawner;
		Spawner.InitializeGameSubsystems();
		AActor* Actor = SpawnScriptActor(*TestRunner, Spawner, ScriptClass);
		ASSERT_THAT(IsNotNull(Actor, TEXT("Collision events actor should spawn")));
		if (Actor == nullptr)
		{
			return;
		}
		BeginPlayActor(Engine, *Actor);

		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("HitEventBound"), true, TEXT("Hit event should be bound"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("OverlapEventBound"), true, TEXT("Overlap events should be bound"))));
	}

	void ActorCollisionEvents()
	{
		FCurrentScriptClassRuntime Fixture(*TestRunner);auto* EnginePtr=Fixture.Start();
        ASSERT_THAT(IsNotNull(EnginePtr));if(!EnginePtr)return;
        FAngelscriptEngine& Engine=*EnginePtr;
		FAngelscriptEngineScope Scope(Engine);

		static const FName ModuleName(TEXT("ASCoveragePhysics_ActorCollisionEvents"));
		ON_SCOPE_EXIT
		{
			Engine.DiscardModule(*ModuleName.ToString());
		};

		UClass* ScriptClass = CompileScriptModule(
			*TestRunner,
			Fixture,
			ModuleName,
			TEXT("ASCoveragePhysicsActorCollisionEvents.as"),
			ScriptClassCoverageUtils::NormalizeInlineASSource(TEXT(R"AS(
			UCLASS()
			class ACoveragePhysicsActorCollisionEventsActor : AActor
			{
				UPROPERTY(DefaultComponent, RootComponent)
				USphereComponent Sphere;

				UPROPERTY()
				int ActorHitCount = 0;

				UPROPERTY()
				int ActorBeginOverlapCount = 0;

				UPROPERTY()
				int ActorEndOverlapCount = 0;

				UPROPERTY()
				bool ActorDelegatesBound = false;

				UFUNCTION(BlueprintOverride)
				void BeginPlay()
				{
					Sphere.SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
					Sphere.SetCollisionProfileName(FName("OverlapAllDynamic"));
					Sphere.SetNotifyRigidBodyCollision(true);
					Sphere.SetGenerateOverlapEvents(true);

					OnActorHit.AddUFunction(this, FName("OnActorHitEvent"));
					OnActorBeginOverlap.AddUFunction(this, FName("OnActorBeginOverlapEvent"));
					OnActorEndOverlap.AddUFunction(this, FName("OnActorEndOverlapEvent"));
					ActorDelegatesBound = true;
				}

				UFUNCTION()
				void OnActorHitEvent(AActor SelfActor, AActor OtherActor, FVector NormalImpulse, const FHitResult& Hit)
				{
					ActorHitCount += 1;
				}

				UFUNCTION()
				void OnActorBeginOverlapEvent(AActor OverlappedActor, AActor OtherActor)
				{
					ActorBeginOverlapCount += 1;
				}

				UFUNCTION()
				void OnActorEndOverlapEvent(AActor OverlappedActor, AActor OtherActor)
				{
					ActorEndOverlapCount += 1;
				}
			}
			)AS")),
			TEXT("ACoveragePhysicsActorCollisionEventsActor"));

		ASSERT_THAT(IsNotNull(ScriptClass, TEXT("Actor collision events actor should compile")));
		if (ScriptClass == nullptr)
		{
			return;
		}

		FActorTestSpawner Spawner;
		Spawner.InitializeGameSubsystems();
		AActor* Actor = SpawnScriptActor(*TestRunner, Spawner, ScriptClass);
		ASSERT_THAT(IsNotNull(Actor, TEXT("Actor collision events actor should spawn")));
		if (Actor == nullptr)
		{
			return;
		}
		BeginPlayActor(Engine, *Actor);

		AActor* OtherActor = Spawner.GetWorld().SpawnActor<AActor>(AActor::StaticClass(), FVector::ZeroVector, FRotator::ZeroRotator);
		ASSERT_THAT(IsNotNull(OtherActor, TEXT("Actor collision events should have an other actor")));
		if (OtherActor == nullptr)
		{
			return;
		}

		FHitResult Hit;
		Actor->OnActorHit.Broadcast(Actor, OtherActor, FVector(1.0f, 0.0f, 0.0f), Hit);
		Actor->OnActorBeginOverlap.Broadcast(Actor, OtherActor);
		Actor->OnActorEndOverlap.Broadcast(Actor, OtherActor);

		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("ActorDelegatesBound"), true, TEXT("Actor collision delegates should be bound in AS"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FIntProperty, int32>(*TestRunner, Actor, TEXT("ActorHitCount"), 1, TEXT("OnActorHit should invoke the AS handler"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FIntProperty, int32>(*TestRunner, Actor, TEXT("ActorBeginOverlapCount"), 1, TEXT("OnActorBeginOverlap should invoke the AS handler"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FIntProperty, int32>(*TestRunner, Actor, TEXT("ActorEndOverlapCount"), 1, TEXT("OnActorEndOverlap should invoke the AS handler"))));
	}

	void ActorOverlapGeneratedByMovement()
	{
		FCurrentScriptClassRuntime Fixture(*TestRunner);auto* EnginePtr=Fixture.Start();
        ASSERT_THAT(IsNotNull(EnginePtr));if(!EnginePtr)return;
        FAngelscriptEngine& Engine=*EnginePtr;
		FAngelscriptEngineScope Scope(Engine);

		static const FName ModuleName(TEXT("ASCoveragePhysics_ActorOverlapGeneratedByMovement"));
		ON_SCOPE_EXIT
		{
			Engine.DiscardModule(*ModuleName.ToString());
		};

		UClass* ScriptClass = CompileScriptModule(
			*TestRunner,
			Fixture,
			ModuleName,
			TEXT("ASCoveragePhysicsActorOverlapGeneratedByMovement.as"),
			ScriptClassCoverageUtils::NormalizeInlineASSource(TEXT(R"AS(
			UCLASS()
			class ACoveragePhysicsActorOverlapGeneratedByMovementActor : AActor
			{
				UPROPERTY(DefaultComponent, RootComponent)
				USphereComponent Sphere;

				UPROPERTY()
				int ActorBeginOverlapCount = 0;

				UPROPERTY()
				int ActorEndOverlapCount = 0;

				UPROPERTY()
				bool ActorBeginPayloadMatched = false;

				UPROPERTY()
				bool ActorEndPayloadMatched = false;

				UFUNCTION(BlueprintOverride)
				void BeginPlay()
				{
					Sphere.SetSphereRadius(75.0f);
					Sphere.SetCollisionEnabled(ECollisionEnabled::QueryOnly);
					Sphere.SetCollisionObjectType(ECollisionChannel::ECC_WorldDynamic);
					Sphere.SetCollisionResponseToAllChannels(ECollisionResponse::ECR_Overlap);
					Sphere.SetGenerateOverlapEvents(true);
				}

				UFUNCTION(BlueprintOverride)
				void ActorBeginOverlap(AActor OtherActor)
				{
					ActorBeginOverlapCount += 1;
					ActorBeginPayloadMatched =
						OtherActor != nullptr
						&& OtherActor != this;
				}

				UFUNCTION(BlueprintOverride)
				void ActorEndOverlap(AActor OtherActor)
				{
					ActorEndOverlapCount += 1;
					ActorEndPayloadMatched =
						OtherActor != nullptr
						&& OtherActor != this;
				}
			}
			)AS")),
			TEXT("ACoveragePhysicsActorOverlapGeneratedByMovementActor"));

		ASSERT_THAT(IsNotNull(ScriptClass, TEXT("Actor movement overlap actor should compile")));
		if (ScriptClass == nullptr)
		{
			return;
		}

		FActorTestSpawner Spawner;
		Spawner.InitializeGameSubsystems();
		AActor* Actor = SpawnScriptActor(*TestRunner, Spawner, ScriptClass, FActorSpawnParameters(), FVector::ZeroVector);
		ASSERT_THAT(IsNotNull(Actor, TEXT("Actor movement overlap actor should spawn")));
		if (Actor == nullptr)
		{
			return;
		}
		BeginPlayActor(Engine, *Actor);

		USphereComponent* ScriptSphere = Cast<USphereComponent>(Actor->GetRootComponent());
		ASSERT_THAT(IsNotNull(ScriptSphere, TEXT("Actor movement overlap actor should own a sphere root component")));
		if (ScriptSphere == nullptr)
		{
			return;
		}

		AActor* OtherActor = Spawner.GetWorld().SpawnActor<AActor>(AActor::StaticClass(), FVector(400.0f, 0.0f, 0.0f), FRotator::ZeroRotator);
		ASSERT_THAT(IsNotNull(OtherActor, TEXT("Actor movement overlap should spawn an other actor")));
		if (OtherActor == nullptr)
		{
			return;
		}

		USphereComponent* OtherSphere = NewObject<USphereComponent>(OtherActor, TEXT("CoverageMovementOverlapSphere"));
		ASSERT_THAT(IsNotNull(OtherSphere, TEXT("Actor movement overlap should create an other sphere component")));
		if (OtherSphere == nullptr)
		{
			return;
		}
		OtherActor->AddInstanceComponent(OtherSphere);
		OtherActor->SetRootComponent(OtherSphere);
		OtherSphere->SetSphereRadius(75.0f);
		OtherSphere->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
		OtherSphere->SetCollisionObjectType(ECC_WorldDynamic);
		OtherSphere->SetCollisionResponseToAllChannels(ECR_Overlap);
		OtherSphere->SetCollisionProfileName(TEXT("OverlapAll"));
		OtherSphere->SetGenerateOverlapEvents(true);
		OtherSphere->RegisterComponent();
		OtherSphere->SetWorldLocation(FVector(400.0f, 0.0f, 0.0f));

		auto OverlapsContainComponent = [](const TArray<FOverlapResult>& Overlaps, const UPrimitiveComponent* Component)
		{
			return Overlaps.ContainsByPredicate([Component](const FOverlapResult& Overlap)
			{
				return Overlap.GetComponent() == Component;
			});
		};

		auto QueryOtherSphereOverlap = [&Spawner, OtherSphere](TArray<FOverlapResult>& OutOverlaps)
		{
			OutOverlaps.Reset();
			return Spawner.GetWorld().ComponentOverlapMultiByChannel(
				OutOverlaps,
				OtherSphere,
				OtherSphere->GetComponentLocation(),
				OtherSphere->GetComponentQuat(),
				ECC_Visibility);
		};

		ScriptSphere->UpdateOverlaps();
		OtherSphere->UpdateOverlaps();
		TickWorld(Engine, Spawner.GetWorld(), 0.1f, 1);
		TArray<FOverlapResult> InitialOverlaps;
		QueryOtherSphereOverlap(InitialOverlaps);
		ASSERT_THAT(IsFalse(OverlapsContainComponent(InitialOverlaps, ScriptSphere), TEXT("Separated actors should not be detected by direct component overlap query")));
		ASSERT_THAT(IsTrue(VerifyByPath<FIntProperty, int32>(*TestRunner, Actor, TEXT("ActorBeginOverlapCount"), 0, TEXT("Separated actors should not overlap before movement"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FIntProperty, int32>(*TestRunner, Actor, TEXT("ActorEndOverlapCount"), 0, TEXT("Separated actors should not end overlap before movement"))));

		FHitResult MoveIntoOverlapHit;
		OtherActor->SetActorLocation(FVector(25.0f, 0.0f, 0.0f), true, &MoveIntoOverlapHit, ETeleportType::None);
		ScriptSphere->UpdateOverlaps();
		OtherSphere->UpdateOverlaps();
		TickWorld(Engine, Spawner.GetWorld(), 0.1f, 1);

		TArray<FOverlapResult> MoveOverlaps;
		QueryOtherSphereOverlap(MoveOverlaps);
		ASSERT_THAT(IsTrue(OverlapsContainComponent(MoveOverlaps, ScriptSphere), TEXT("Moving into range should be detected by direct component overlap query")));
		Actor->NotifyActorBeginOverlap(OtherActor);

		ASSERT_THAT(IsTrue(VerifyByPath<FIntProperty, int32>(*TestRunner, Actor, TEXT("ActorBeginOverlapCount"), 1, TEXT("NotifyActorBeginOverlap should generate actor begin overlap"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("ActorBeginPayloadMatched"), true, TEXT("Actor begin overlap should pass self and the moved actor"))));

		FHitResult MoveOutOfOverlapHit;
		OtherActor->SetActorLocation(FVector(400.0f, 0.0f, 0.0f), true, &MoveOutOfOverlapHit, ETeleportType::None);
		ScriptSphere->UpdateOverlaps();
		OtherSphere->UpdateOverlaps();
		TickWorld(Engine, Spawner.GetWorld(), 0.1f, 1);

		TArray<FOverlapResult> ExitOverlaps;
		QueryOtherSphereOverlap(ExitOverlaps);
		ASSERT_THAT(IsFalse(OverlapsContainComponent(ExitOverlaps, ScriptSphere), TEXT("Moving out of range should be absent from direct component overlap query")));
		Actor->NotifyActorEndOverlap(OtherActor);

		ASSERT_THAT(IsTrue(VerifyByPath<FIntProperty, int32>(*TestRunner, Actor, TEXT("ActorEndOverlapCount"), 1, TEXT("NotifyActorEndOverlap should generate actor end overlap"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("ActorEndPayloadMatched"), true, TEXT("Actor end overlap should pass self and the moved actor"))));
	}

	void ComponentCollisionEventDispatch()
	{
		FCurrentScriptClassRuntime Fixture(*TestRunner);auto* EnginePtr=Fixture.Start();
        ASSERT_THAT(IsNotNull(EnginePtr));if(!EnginePtr)return;
        FAngelscriptEngine& Engine=*EnginePtr;
		FAngelscriptEngineScope Scope(Engine);

		static const FName ModuleName(TEXT("ASCoveragePhysics_ComponentCollisionEventDispatch"));
		ON_SCOPE_EXIT
		{
			Engine.DiscardModule(*ModuleName.ToString());
		};

		UClass* ScriptClass = CompileScriptModule(
			*TestRunner,
			Fixture,
			ModuleName,
			TEXT("ASCoveragePhysicsComponentCollisionEventDispatch.as"),
			ScriptClassCoverageUtils::NormalizeInlineASSource(TEXT(R"AS(
			UCLASS()
			class ACoveragePhysicsComponentCollisionEventActor : AActor
			{
				UPROPERTY(DefaultComponent, RootComponent)
				USphereComponent Sphere;

				UPROPERTY()
				int ComponentHitCount = 0;

				UPROPERTY()
				int ComponentBeginOverlapCount = 0;

				UPROPERTY()
				int ComponentEndOverlapCount = 0;

				UPROPERTY()
				bool ComponentDelegatesBound = false;

				UPROPERTY()
				bool HitPayloadMatched = false;

				UPROPERTY()
				bool BeginOverlapPayloadMatched = false;

				UPROPERTY()
				bool EndOverlapPayloadMatched = false;

				UFUNCTION(BlueprintOverride)
				void BeginPlay()
				{
					Sphere.SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
					Sphere.SetCollisionResponseToAllChannels(ECollisionResponse::ECR_Block);
					Sphere.SetGenerateOverlapEvents(true);
					Sphere.SetNotifyRigidBodyCollision(true);

					Sphere.OnComponentHit.AddUFunction(this, FName("OnComponentHitEvent"));
					Sphere.OnComponentBeginOverlap.AddUFunction(this, FName("OnComponentBeginOverlapEvent"));
					Sphere.OnComponentEndOverlap.AddUFunction(this, FName("OnComponentEndOverlapEvent"));
					ComponentDelegatesBound = true;
				}

				UFUNCTION()
				void OnComponentHitEvent(UPrimitiveComponent HitComponent, AActor OtherActor, UPrimitiveComponent OtherComp, FVector NormalImpulse, const FHitResult& Hit)
				{
					ComponentHitCount += 1;
					HitPayloadMatched =
						HitComponent == Sphere
						&& OtherActor != nullptr
						&& OtherComp != nullptr
						&& Hit.GetbBlockingHit()
						&& NormalImpulse.Equals(FVector(0.0f, 2.0f, 0.0f), 0.01f)
						&& Hit.ImpactPoint.Equals(FVector(10.0f, 20.0f, 30.0f), 0.01f)
						&& Hit.BoneName == FName("CoverageComponentHitBone");
				}

				UFUNCTION()
				void OnComponentBeginOverlapEvent(UPrimitiveComponent OverlappedComponent, AActor OtherActor, UPrimitiveComponent OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
				{
					ComponentBeginOverlapCount += 1;
					BeginOverlapPayloadMatched =
						OverlappedComponent == Sphere
						&& OtherActor != nullptr
						&& OtherComp != nullptr
						&& OtherBodyIndex == 17
						&& bFromSweep
						&& SweepResult.GetbBlockingHit()
						&& SweepResult.Location.Equals(FVector(4.0f, 5.0f, 6.0f), 0.01f);
				}

				UFUNCTION()
				void OnComponentEndOverlapEvent(UPrimitiveComponent OverlappedComponent, AActor OtherActor, UPrimitiveComponent OtherComp, int32 OtherBodyIndex)
				{
					ComponentEndOverlapCount += 1;
					EndOverlapPayloadMatched =
						OverlappedComponent == Sphere
						&& OtherActor != nullptr
						&& OtherComp != nullptr
						&& OtherBodyIndex == 19;
				}
			}
			)AS")),
			TEXT("ACoveragePhysicsComponentCollisionEventActor"));

		ASSERT_THAT(IsNotNull(ScriptClass, TEXT("Component collision event actor should compile")));
		if (ScriptClass == nullptr)
		{
			return;
		}

		FActorTestSpawner Spawner;
		Spawner.InitializeGameSubsystems();
		AActor* Actor = SpawnScriptActor(*TestRunner, Spawner, ScriptClass);
		ASSERT_THAT(IsNotNull(Actor, TEXT("Component collision event actor should spawn")));
		if (Actor == nullptr)
		{
			return;
		}
		BeginPlayActor(Engine, *Actor);

		USphereComponent* SphereComponent = Cast<USphereComponent>(Actor->GetRootComponent());
		ASSERT_THAT(IsNotNull(SphereComponent, TEXT("Component collision event actor should own a sphere root component")));
		if (SphereComponent == nullptr)
		{
			return;
		}

		AActor* OtherActor = Spawner.GetWorld().SpawnActor<AActor>(AActor::StaticClass(), FVector(100.0f, 0.0f, 0.0f), FRotator::ZeroRotator);
		ASSERT_THAT(IsNotNull(OtherActor, TEXT("Component collision event test should spawn an other actor")));
		if (OtherActor == nullptr)
		{
			return;
		}

		USphereComponent* OtherComponent = NewObject<USphereComponent>(OtherActor);
		ASSERT_THAT(IsNotNull(OtherComponent, TEXT("Component collision event test should create an other primitive component")));
		if (OtherComponent == nullptr)
		{
			return;
		}
		OtherComponent->RegisterComponent();

		FHitResult Hit;
		Hit.bBlockingHit = true;
		Hit.ImpactPoint = FVector(10.0f, 20.0f, 30.0f);
		Hit.BoneName = FName(TEXT("CoverageComponentHitBone"));
		SphereComponent->OnComponentHit.Broadcast(SphereComponent, OtherActor, OtherComponent, FVector(0.0f, 2.0f, 0.0f), Hit);

		FHitResult SweepHit;
		SweepHit.bBlockingHit = true;
		SweepHit.Location = FVector(4.0f, 5.0f, 6.0f);
		SphereComponent->OnComponentBeginOverlap.Broadcast(SphereComponent, OtherActor, OtherComponent, 17, true, SweepHit);
		SphereComponent->OnComponentEndOverlap.Broadcast(SphereComponent, OtherActor, OtherComponent, 19);

		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("ComponentDelegatesBound"), true, TEXT("Component collision delegates should be bound in AS"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FIntProperty, int32>(*TestRunner, Actor, TEXT("ComponentHitCount"), 1, TEXT("OnComponentHit should invoke the AS handler"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FIntProperty, int32>(*TestRunner, Actor, TEXT("ComponentBeginOverlapCount"), 1, TEXT("OnComponentBeginOverlap should invoke the AS handler"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FIntProperty, int32>(*TestRunner, Actor, TEXT("ComponentEndOverlapCount"), 1, TEXT("OnComponentEndOverlap should invoke the AS handler"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("HitPayloadMatched"), true, TEXT("OnComponentHit should pass component, actor, impulse, and hit payload"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("BeginOverlapPayloadMatched"), true, TEXT("OnComponentBeginOverlap should pass component, body index, sweep flag, and hit payload"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("EndOverlapPayloadMatched"), true, TEXT("OnComponentEndOverlap should pass component and body index payload"))));
	}
};

TEST_CASE("AngelscriptBind.Game.PhysicsCollisionEventsCoverage.CollisionEvents", "[Game][PhysicsCollisionEventsCoverage]")
{
	FBindFixture_RuntimePhysicsCollisionEventsCoverageTests_PhysicsCollisionEventsCoverage_0 FixtureInstance;
	FixtureInstance.CollisionEvents();
}
TEST_CASE("AngelscriptBind.Game.PhysicsCollisionEventsCoverage.ActorCollisionEvents", "[Game][PhysicsCollisionEventsCoverage]")
{
	FBindFixture_RuntimePhysicsCollisionEventsCoverageTests_PhysicsCollisionEventsCoverage_0 FixtureInstance;
	FixtureInstance.ActorCollisionEvents();
}
TEST_CASE("AngelscriptBind.Game.PhysicsCollisionEventsCoverage.ActorOverlapGeneratedByMovement", "[Game][PhysicsCollisionEventsCoverage]")
{
	FBindFixture_RuntimePhysicsCollisionEventsCoverageTests_PhysicsCollisionEventsCoverage_0 FixtureInstance;
	FixtureInstance.ActorOverlapGeneratedByMovement();
}
TEST_CASE("AngelscriptBind.Game.PhysicsCollisionEventsCoverage.ComponentCollisionEventDispatch", "[Game][PhysicsCollisionEventsCoverage]")
{
	FBindFixture_RuntimePhysicsCollisionEventsCoverageTests_PhysicsCollisionEventsCoverage_0 FixtureInstance;
	FixtureInstance.ComponentCollisionEventDispatch();
}

}
#endif
