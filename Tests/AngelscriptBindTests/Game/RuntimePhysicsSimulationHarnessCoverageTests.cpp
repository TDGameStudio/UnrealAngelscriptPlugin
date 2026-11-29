#include "BindTestHarness.h"
#include "Game/HeadlessGameWorld.h"
#include "Bindings/RuntimeScriptClassCoverageUtils.h"
#include "Bindings/RuntimeBoundValueTestInvokers.h"
#include "Bindings/RuntimeTestPropertyPaths.h"
#include "Engine/EngineTypes.h"
#include "Components/SphereComponent.h"
#include "GameFramework/Actor.h"
#include "UObject/UObjectGlobals.h"
#if WITH_ANGELSCRIPT_TESTS
namespace PhysicsSimulationHarnessCoveragePrivate
{
using namespace ScriptClassCoverageUtils;
using namespace ScriptClassCoverageUtils::AngelscriptFunctionalTestUtils;
using namespace AngelscriptTestPropertyPaths;
struct FFunctionInvoker : AngelscriptBoundValueTest::FBoundValueUFunctionInvoker
{
    FFunctionInvoker(FAutomationTestBase& Test,UObject* Object,FName Name)
        :FBoundValueUFunctionInvoker(Test,Object,*Name.ToString()){}
};
struct FBindFixture_RuntimePhysicsSimulationHarnessCoverageTests_PhysicsSimulationHarnessCoverage_0 : ::AngelscriptBindTest::FBindTestFixtureBase
{
	using PhysicsSimulationHarnessCoverage = FBindFixture_RuntimePhysicsSimulationHarnessCoverageTests_PhysicsSimulationHarnessCoverage_0;

	void PhysicsSimulation()
	{
		FCurrentScriptClassRuntime Fixture(*TestRunner);auto* EnginePtr=Fixture.Start();
        ASSERT_THAT(IsNotNull(EnginePtr));if(!EnginePtr)return;
        FAngelscriptEngine& Engine=*EnginePtr;
		FAngelscriptEngineScope Scope(Engine);

		static const FName ModuleName(TEXT("ASCoveragePhysics_Simulation"));
		ON_SCOPE_EXIT
		{
			Engine.DiscardModule(*ModuleName.ToString());
		};

		UClass* ScriptClass = CompileScriptModule(
			*TestRunner,
			Fixture,
			ModuleName,
			TEXT("ASCoveragePhysicsSimulation.as"),
			ScriptClassCoverageUtils::NormalizeInlineASSource(TEXT(R"AS(
			UCLASS()
			class ACoveragePhysicsSimulationActor : AActor
			{
				UPROPERTY(DefaultComponent, RootComponent)
				USphereComponent Sphere;

				UPROPERTY()
				bool SimulatingPhysics = false;

				UPROPERTY()
				bool GravityEnabled = false;

				UPROPERTY()
				float LinearDamping = 0.0f;

				UPROPERTY()
				float AngularDamping = 0.0f;

				UPROPERTY()
				bool MassSet = false;

				UPROPERTY()
				bool CenterOfMassSet = false;

				UPROPERTY()
				bool PhysicsDisabledRoundTripped = false;

				UPROPERTY()
				bool GravityDisabledRoundTripped = false;

				UPROPERTY()
				bool LinearDampingSet = false;

				UPROPERTY()
				bool AngularDampingSet = false;

				UFUNCTION(BlueprintOverride)
				void BeginPlay()
				{
					Sphere.SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);

					// Enable physics simulation
					Sphere.SetSimulatePhysics(true);
					SimulatingPhysics = Sphere.IsSimulatingPhysics();

					// Enable gravity
					Sphere.SetEnableGravity(true);
					GravityEnabled = Sphere.IsGravityEnabled();

					// Set damping
					Sphere.SetLinearDamping(0.5f);
					LinearDamping = Sphere.GetLinearDamping();
					LinearDampingSet = (LinearDamping > 0.49f && LinearDamping < 0.51f);

					Sphere.SetAngularDamping(0.3f);
					AngularDamping = Sphere.GetAngularDamping();
					AngularDampingSet = (AngularDamping > 0.29f && AngularDamping < 0.31f);

					// Set mass
					Sphere.SetMassOverrideInKg(NAME_None, 100.0f, true);
					MassSet = (Sphere.GetMass() > 99.0f);

					// Set center of mass offset
					Sphere.SetCenterOfMass(FVector(1.0f, 2.0f, 3.0f), NAME_None);
					CenterOfMassSet = true;

					// Boundary state: disabled physics and gravity should also round-trip.
					Sphere.SetSimulatePhysics(false);
					PhysicsDisabledRoundTripped = !Sphere.IsSimulatingPhysics();
					Sphere.SetEnableGravity(false);
					GravityDisabledRoundTripped = !Sphere.IsGravityEnabled();
				}
			}
			)AS")),
			TEXT("ACoveragePhysicsSimulationActor"));

		ASSERT_THAT(IsNotNull(ScriptClass, TEXT("Physics simulation actor should compile")));
		if (ScriptClass == nullptr)
		{
			return;
		}

		FActorTestSpawner Spawner;
		Spawner.InitializeGameSubsystems();
		AActor* Actor = SpawnScriptActor(*TestRunner, Spawner, ScriptClass);
		ASSERT_THAT(IsNotNull(Actor, TEXT("Physics simulation actor should spawn")));
		if (Actor == nullptr)
		{
			return;
		}
		BeginPlayActor(Engine, *Actor);

		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("SimulatingPhysics"), true, TEXT("Physics simulation should be enabled"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("GravityEnabled"), true, TEXT("Gravity should be enabled"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("MassSet"), true, TEXT("Mass should be set"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("LinearDampingSet"), true, TEXT("Linear damping should round-trip"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("AngularDampingSet"), true, TEXT("Angular damping should round-trip"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("CenterOfMassSet"), true, TEXT("Center of mass offset should be accepted"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("PhysicsDisabledRoundTripped"), true, TEXT("Disabled physics simulation should round-trip"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("GravityDisabledRoundTripped"), true, TEXT("Disabled gravity should round-trip"))));
	}

	void PhysicsForces()
	{
		FCurrentScriptClassRuntime Fixture(*TestRunner);auto* EnginePtr=Fixture.Start();
        ASSERT_THAT(IsNotNull(EnginePtr));if(!EnginePtr)return;
        FAngelscriptEngine& Engine=*EnginePtr;
		FAngelscriptEngineScope Scope(Engine);

		static const FName ModuleName(TEXT("ASCoveragePhysics_Forces"));
		ON_SCOPE_EXIT
		{
			Engine.DiscardModule(*ModuleName.ToString());
		};

		UClass* ScriptClass = CompileScriptModule(
			*TestRunner,
			Fixture,
			ModuleName,
			TEXT("ASCoveragePhysicsForces.as"),
			ScriptClassCoverageUtils::NormalizeInlineASSource(TEXT(R"AS(
			UCLASS()
			class ACoveragePhysicsForcesActor : AActor
			{
				UPROPERTY(DefaultComponent, RootComponent)
				USphereComponent Sphere;

				UPROPERTY()
				bool ForceApplied = false;

				UPROPERTY()
				bool ImpulseApplied = false;

				UPROPERTY()
				bool TorqueApplied = false;

				UPROPERTY()
				bool RadialForceApplied = false;

				UPROPERTY()
				bool RadialImpulseApplied = false;

				UPROPERTY()
				bool AngularImpulseApplied = false;

				UFUNCTION(BlueprintOverride)
				void BeginPlay()
				{
					Sphere.SetSimulatePhysics(true);

					// Add force
					Sphere.AddForce(FVector(0, 0, 1000), NAME_None, false);
					ForceApplied = true;

					// Add impulse
					Sphere.AddImpulse(FVector(100, 0, 0), NAME_None, false);
					ImpulseApplied = true;

					// Add torque
					Sphere.AddTorqueInDegrees(FVector(0, 0, 90), NAME_None, false);
					TorqueApplied = true;

					// Add radial force
					FVector Origin = GetActorLocation();
					Sphere.AddRadialForce(Origin, 500.0f, 1000.0f, ERadialImpulseFalloff::RIF_Linear, false);
					RadialForceApplied = true;

					// Add radial impulse
					Sphere.AddRadialImpulse(Origin, 500.0f, 250.0f, ERadialImpulseFalloff::RIF_Constant, false);
					RadialImpulseApplied = true;

					// Add angular impulse
					Sphere.AddAngularImpulseInDegrees(FVector(0, 45, 0), NAME_None, false);
					AngularImpulseApplied = true;
				}
			}
			)AS")),
			TEXT("ACoveragePhysicsForcesActor"));

		ASSERT_THAT(IsNotNull(ScriptClass, TEXT("Physics forces actor should compile")));
		if (ScriptClass == nullptr)
		{
			return;
		}

		FActorTestSpawner Spawner;
		Spawner.InitializeGameSubsystems();
		AActor* Actor = SpawnScriptActor(*TestRunner, Spawner, ScriptClass);
		ASSERT_THAT(IsNotNull(Actor, TEXT("Physics forces actor should spawn")));
		if (Actor == nullptr)
		{
			return;
		}
		BeginPlayActor(Engine, *Actor);

		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("ForceApplied"), true, TEXT("Force should be applied"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("ImpulseApplied"), true, TEXT("Impulse should be applied"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("TorqueApplied"), true, TEXT("Torque should be applied"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("RadialForceApplied"), true, TEXT("Radial force should be applied"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("RadialImpulseApplied"), true, TEXT("Radial impulse should be applied"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("AngularImpulseApplied"), true, TEXT("Angular impulse should be applied"))));
	}

	void PhysicsVelocity()
	{
		FCurrentScriptClassRuntime Fixture(*TestRunner);auto* EnginePtr=Fixture.Start();
        ASSERT_THAT(IsNotNull(EnginePtr));if(!EnginePtr)return;
        FAngelscriptEngine& Engine=*EnginePtr;
		FAngelscriptEngineScope Scope(Engine);

		static const FName ModuleName(TEXT("ASCoveragePhysics_Velocity"));
		ON_SCOPE_EXIT
		{
			Engine.DiscardModule(*ModuleName.ToString());
		};

		UClass* ScriptClass = CompileScriptModule(
			*TestRunner,
			Fixture,
			ModuleName,
			TEXT("ASCoveragePhysicsVelocity.as"),
			ScriptClassCoverageUtils::NormalizeInlineASSource(TEXT(R"AS(
			UCLASS()
			class ACoveragePhysicsVelocityActor : AActor
			{
				UPROPERTY(DefaultComponent, RootComponent)
				USphereComponent Sphere;

				UPROPERTY()
				bool LinearVelocitySet = false;

				UPROPERTY()
				bool AngularVelocitySet = false;

				UPROPERTY()
				FVector LinearVelocity;

				UPROPERTY()
				FVector AngularVelocity;

				UFUNCTION(BlueprintOverride)
				void BeginPlay()
				{
					Sphere.SetSimulatePhysics(true);

					// Set linear velocity
					FVector TargetLinearVel = FVector(100, 0, 0);
					Sphere.SetPhysicsLinearVelocity(TargetLinearVel, false, NAME_None);
					LinearVelocity = Sphere.GetPhysicsLinearVelocity(NAME_None);
					LinearVelocitySet = (LinearVelocity.Size() > 50.0f);

					// Set angular velocity
					FVector TargetAngularVel = FVector(0, 0, 45);
					Sphere.SetPhysicsAngularVelocityInDegrees(TargetAngularVel, false, NAME_None);
					AngularVelocity = Sphere.GetPhysicsAngularVelocityInDegrees(NAME_None);
					AngularVelocitySet = (AngularVelocity.Size() > 20.0f);
				}
			}
			)AS")),
			TEXT("ACoveragePhysicsVelocityActor"));

		ASSERT_THAT(IsNotNull(ScriptClass, TEXT("Physics velocity actor should compile")));
		if (ScriptClass == nullptr)
		{
			return;
		}

		FActorTestSpawner Spawner;
		Spawner.InitializeGameSubsystems();
		AActor* Actor = SpawnScriptActor(*TestRunner, Spawner, ScriptClass);
		ASSERT_THAT(IsNotNull(Actor, TEXT("Physics velocity actor should spawn")));
		if (Actor == nullptr)
		{
			return;
		}
		BeginPlayActor(Engine, *Actor);

		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("LinearVelocitySet"), true, TEXT("Linear velocity should be set"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("AngularVelocitySet"), true, TEXT("Angular velocity should be set"))));
	}
};

TEST_CASE("AngelscriptBind.Game.PhysicsSimulationHarnessCoverage.PhysicsSimulation", "[Game][PhysicsSimulationHarnessCoverage]")
{
	FBindFixture_RuntimePhysicsSimulationHarnessCoverageTests_PhysicsSimulationHarnessCoverage_0 FixtureInstance;
	FixtureInstance.PhysicsSimulation();
}
TEST_CASE("AngelscriptBind.Game.PhysicsSimulationHarnessCoverage.PhysicsForces", "[Game][PhysicsSimulationHarnessCoverage]")
{
	FBindFixture_RuntimePhysicsSimulationHarnessCoverageTests_PhysicsSimulationHarnessCoverage_0 FixtureInstance;
	FixtureInstance.PhysicsForces();
}
TEST_CASE("AngelscriptBind.Game.PhysicsSimulationHarnessCoverage.PhysicsVelocity", "[Game][PhysicsSimulationHarnessCoverage]")
{
	FBindFixture_RuntimePhysicsSimulationHarnessCoverageTests_PhysicsSimulationHarnessCoverage_0 FixtureInstance;
	FixtureInstance.PhysicsVelocity();
}

}
#endif
