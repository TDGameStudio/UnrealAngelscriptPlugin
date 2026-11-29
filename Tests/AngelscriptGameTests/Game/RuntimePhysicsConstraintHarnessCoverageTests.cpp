#include "BindTestHarness.h"
#include "Game/HeadlessGameWorld.h"
#include "Bindings/RuntimeScriptClassCoverageUtils.h"
#include "Bindings/RuntimeBoundValueTestInvokers.h"
#include "Bindings/RuntimeTestPropertyPaths.h"
#include "Engine/EngineTypes.h"
#include "Components/SphereComponent.h"
#include "PhysicsEngine/PhysicsConstraintComponent.h"
#include "GameFramework/Actor.h"
#include "UObject/UObjectGlobals.h"
#if WITH_ANGELSCRIPT_TESTS
namespace PhysicsConstraintHarnessCoveragePrivate
{
using namespace ScriptClassCoverageUtils;
using namespace ScriptClassCoverageUtils::AngelscriptFunctionalTestUtils;
using namespace AngelscriptTestPropertyPaths;
struct FFunctionInvoker : AngelscriptBoundValueTest::FBoundValueUFunctionInvoker
{
    FFunctionInvoker(FAutomationTestBase& Test,UObject* Object,FName Name)
        :FBoundValueUFunctionInvoker(Test,Object,*Name.ToString()){}
};
struct FBindFixture_RuntimePhysicsConstraintHarnessCoverageTests_PhysicsConstraintHarnessCoverage_0 : ::AngelscriptBindTest::FBindTestFixtureBase
{
	using PhysicsConstraintHarnessCoverage = FBindFixture_RuntimePhysicsConstraintHarnessCoverageTests_PhysicsConstraintHarnessCoverage_0;

	void PhysicsConstraintComponentSettings()
	{
		FCurrentScriptClassRuntime Fixture(*TestRunner);auto* EnginePtr=Fixture.Start();
        ASSERT_THAT(IsNotNull(EnginePtr));if(!EnginePtr)return;
        FAngelscriptEngine& Engine=*EnginePtr;
		FAngelscriptEngineScope Scope(Engine);

		static const FName ModuleName(TEXT("ASCoveragePhysics_Constraint"));
		ON_SCOPE_EXIT
		{
			Engine.DiscardModule(*ModuleName.ToString());
		};

		UClass* ScriptClass = CompileScriptModule(
			*TestRunner,
			Fixture,
			ModuleName,
			TEXT("ASCoveragePhysicsConstraint.as"),
			ScriptClassCoverageUtils::NormalizeInlineASSource(TEXT(R"AS(
			UCLASS()
			class ACoveragePhysicsConstraintActor : AActor
			{
				UPROPERTY(DefaultComponent, RootComponent)
				USceneComponent Root;

				UPROPERTY(DefaultComponent, Attach=Root)
				USphereComponent BodyA;

				UPROPERTY(DefaultComponent, Attach=Root)
				USphereComponent BodyB;

				UPROPERTY(DefaultComponent, Attach=Root)
				UPhysicsConstraintComponent Constraint;

				UPROPERTY()
				bool ConstrainedComponentsSet = false;

				UPROPERTY()
				bool LinearLimitsSet = false;

				UPROPERTY()
				bool AngularLimitsSet = false;

				UPROPERTY()
				bool LinearDriveSet = false;

				UPROPERTY()
				bool ConstraintBroken = false;

				UFUNCTION(BlueprintOverride)
				void BeginPlay()
				{
					BodyA.SetSimulatePhysics(true);
					BodyB.SetSimulatePhysics(true);
					Constraint.SetConstrainedComponents(BodyA, NAME_None, BodyB, NAME_None);

					UPrimitiveComponent OutA;
					FName BoneA;
					UPrimitiveComponent OutB;
					FName BoneB;
					Constraint.GetConstrainedComponents(OutA, BoneA, OutB, BoneB);
					ConstrainedComponentsSet = OutA == BodyA && OutB == BodyB;

					Constraint.SetLinearXLimit(ELinearConstraintMotion::LCM_Locked, 0.0f);
					Constraint.SetLinearYLimit(ELinearConstraintMotion::LCM_Limited, 25.0f);
					Constraint.SetLinearZLimit(ELinearConstraintMotion::LCM_Free, 0.0f);
					LinearLimitsSet = true;

					Constraint.SetAngularSwing1Limit(EAngularConstraintMotion::ACM_Limited, 45.0f);
					Constraint.SetAngularSwing2Limit(EAngularConstraintMotion::ACM_Locked, 0.0f);
					Constraint.SetAngularTwistLimit(EAngularConstraintMotion::ACM_Free, 0.0f);
					AngularLimitsSet = true;

					Constraint.SetLinearPositionDrive(true, false, true);
					Constraint.SetLinearPositionTarget(FVector(5.0f, 0.0f, 10.0f));
					LinearDriveSet = true;

					Constraint.BreakConstraint();
					ConstraintBroken = true;
				}
			}
			)AS")),
			TEXT("ACoveragePhysicsConstraintActor"));

		ASSERT_THAT(IsNotNull(ScriptClass, TEXT("Physics constraint actor should compile")));
		if (ScriptClass == nullptr)
		{
			return;
		}

		FActorTestSpawner Spawner;
		Spawner.InitializeGameSubsystems();
		AActor* Actor = SpawnScriptActor(*TestRunner, Spawner, ScriptClass);
		ASSERT_THAT(IsNotNull(Actor, TEXT("Physics constraint actor should spawn")));
		if (Actor == nullptr)
		{
			return;
		}
		BeginPlayActor(Engine, *Actor);

		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("ConstrainedComponentsSet"), true, TEXT("Physics constraint should round-trip constrained components"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("LinearLimitsSet"), true, TEXT("Physics constraint linear limit methods should be AS-visible"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("AngularLimitsSet"), true, TEXT("Physics constraint angular limit methods should be AS-visible"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("LinearDriveSet"), true, TEXT("Physics constraint linear drive target methods should be AS-visible"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("ConstraintBroken"), true, TEXT("Physics constraint break method should be AS-visible"))));

		UActorComponent* ConstraintComponent = Actor->FindComponentByClass<UPhysicsConstraintComponent>();
		ASSERT_THAT(IsNotNull(ConstraintComponent, TEXT("Physics constraint component should exist on the spawned actor")));
		if (ConstraintComponent == nullptr)
		{
			return;
		}
		UClass* ConstraintClass = ConstraintComponent->GetClass();
		ASSERT_THAT(IsNotNull(ConstraintClass->FindFunctionByName(TEXT("SetConstrainedComponents")), TEXT("SetConstrainedComponents should be reflected")));
		ASSERT_THAT(IsNotNull(ConstraintClass->FindFunctionByName(TEXT("SetLinearXLimit")), TEXT("SetLinearXLimit should be reflected")));
		ASSERT_THAT(IsNotNull(ConstraintClass->FindFunctionByName(TEXT("SetLinearYLimit")), TEXT("SetLinearYLimit should be reflected")));
		ASSERT_THAT(IsNotNull(ConstraintClass->FindFunctionByName(TEXT("SetLinearZLimit")), TEXT("SetLinearZLimit should be reflected")));
		ASSERT_THAT(IsNotNull(ConstraintClass->FindFunctionByName(TEXT("SetAngularSwing1Limit")), TEXT("SetAngularSwing1Limit should be reflected")));
		ASSERT_THAT(IsNotNull(ConstraintClass->FindFunctionByName(TEXT("SetAngularSwing2Limit")), TEXT("SetAngularSwing2Limit should be reflected")));
		ASSERT_THAT(IsNotNull(ConstraintClass->FindFunctionByName(TEXT("SetAngularTwistLimit")), TEXT("SetAngularTwistLimit should be reflected")));
		ASSERT_THAT(IsNotNull(ConstraintClass->FindFunctionByName(TEXT("SetLinearPositionDrive")), TEXT("SetLinearPositionDrive should be reflected")));
		ASSERT_THAT(IsNotNull(ConstraintClass->FindFunctionByName(TEXT("SetLinearPositionTarget")), TEXT("SetLinearPositionTarget should be reflected")));
		ASSERT_THAT(IsNotNull(ConstraintClass->FindFunctionByName(TEXT("BreakConstraint")), TEXT("BreakConstraint should be reflected")));
	}

	void PhysicsConstraintPresetRecipes()
	{
		FCurrentScriptClassRuntime Fixture(*TestRunner);auto* EnginePtr=Fixture.Start();
        ASSERT_THAT(IsNotNull(EnginePtr));if(!EnginePtr)return;
        FAngelscriptEngine& Engine=*EnginePtr;
		FAngelscriptEngineScope Scope(Engine);

		static const FName ModuleName(TEXT("ASCoveragePhysics_ConstraintPresetRecipes"));
		ON_SCOPE_EXIT
		{
			Engine.DiscardModule(*ModuleName.ToString());
		};

		UClass* ScriptClass = CompileScriptModule(
			*TestRunner,
			Fixture,
			ModuleName,
			TEXT("ASCoveragePhysicsConstraintPresetRecipes.as"),
			ScriptClassCoverageUtils::NormalizeInlineASSource(TEXT(R"AS(
			UCLASS()
			class ACoveragePhysicsConstraintPresetRecipesActor : AActor
			{
				UPROPERTY(DefaultComponent, RootComponent)
				USceneComponent Root;

				UPROPERTY(DefaultComponent, Attach=Root)
				USphereComponent BodyA;

				UPROPERTY(DefaultComponent, Attach=Root)
				USphereComponent BodyB;

				UPROPERTY(DefaultComponent, Attach=Root)
				UPhysicsConstraintComponent Constraint;

				UPROPERTY()
				bool HingeRecipeConfigured = false;

				UPROPERTY()
				bool PrismaticRecipeConfigured = false;

				UPROPERTY()
				bool BallSocketRecipeConfigured = false;

				UPROPERTY()
				bool FixedRecipeConfigured = false;

				UPROPERTY()
				bool DriveTargetsConfigured = false;

				UFUNCTION(BlueprintOverride)
				void BeginPlay()
				{
					Constraint.SetConstrainedComponents(BodyA, NAME_None, BodyB, NAME_None);

					Constraint.SetLinearXLimit(ELinearConstraintMotion::LCM_Locked, 0.0f);
					Constraint.SetLinearYLimit(ELinearConstraintMotion::LCM_Locked, 0.0f);
					Constraint.SetLinearZLimit(ELinearConstraintMotion::LCM_Locked, 0.0f);
					Constraint.SetAngularSwing1Limit(EAngularConstraintMotion::ACM_Locked, 0.0f);
					Constraint.SetAngularSwing2Limit(EAngularConstraintMotion::ACM_Locked, 0.0f);
					Constraint.SetAngularTwistLimit(EAngularConstraintMotion::ACM_Free, 0.0f);
					HingeRecipeConfigured = true;

					Constraint.SetLinearXLimit(ELinearConstraintMotion::LCM_Limited, 40.0f);
					Constraint.SetLinearYLimit(ELinearConstraintMotion::LCM_Locked, 0.0f);
					Constraint.SetLinearZLimit(ELinearConstraintMotion::LCM_Locked, 0.0f);
					Constraint.SetAngularSwing1Limit(EAngularConstraintMotion::ACM_Locked, 0.0f);
					Constraint.SetAngularSwing2Limit(EAngularConstraintMotion::ACM_Locked, 0.0f);
					Constraint.SetAngularTwistLimit(EAngularConstraintMotion::ACM_Locked, 0.0f);
					PrismaticRecipeConfigured = true;

					Constraint.SetLinearXLimit(ELinearConstraintMotion::LCM_Locked, 0.0f);
					Constraint.SetLinearYLimit(ELinearConstraintMotion::LCM_Locked, 0.0f);
					Constraint.SetLinearZLimit(ELinearConstraintMotion::LCM_Locked, 0.0f);
					Constraint.SetAngularSwing1Limit(EAngularConstraintMotion::ACM_Limited, 35.0f);
					Constraint.SetAngularSwing2Limit(EAngularConstraintMotion::ACM_Limited, 35.0f);
					Constraint.SetAngularTwistLimit(EAngularConstraintMotion::ACM_Limited, 20.0f);
					BallSocketRecipeConfigured = true;

					Constraint.SetLinearXLimit(ELinearConstraintMotion::LCM_Locked, 0.0f);
					Constraint.SetLinearYLimit(ELinearConstraintMotion::LCM_Locked, 0.0f);
					Constraint.SetLinearZLimit(ELinearConstraintMotion::LCM_Locked, 0.0f);
					Constraint.SetAngularSwing1Limit(EAngularConstraintMotion::ACM_Locked, 0.0f);
					Constraint.SetAngularSwing2Limit(EAngularConstraintMotion::ACM_Locked, 0.0f);
					Constraint.SetAngularTwistLimit(EAngularConstraintMotion::ACM_Locked, 0.0f);
					FixedRecipeConfigured = true;

					Constraint.SetLinearPositionDrive(true, true, true);
					Constraint.SetLinearPositionTarget(FVector(10.0f, 20.0f, 30.0f));
					DriveTargetsConfigured = true;
				}
			}
			)AS")),
			TEXT("ACoveragePhysicsConstraintPresetRecipesActor"));

		ASSERT_THAT(IsNotNull(ScriptClass, TEXT("Physics constraint preset recipe actor should compile")));
		if (ScriptClass == nullptr)
		{
			return;
		}

		FActorTestSpawner Spawner;
		Spawner.InitializeGameSubsystems();
		AActor* Actor = SpawnScriptActor(*TestRunner, Spawner, ScriptClass);
		ASSERT_THAT(IsNotNull(Actor, TEXT("Physics constraint preset recipe actor should spawn")));
		if (Actor == nullptr)
		{
			return;
		}
		BeginPlayActor(Engine, *Actor);

		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("HingeRecipeConfigured"), true, TEXT("Hinge constraint recipe should configure locked linear axes and a free twist axis"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("PrismaticRecipeConfigured"), true, TEXT("Prismatic constraint recipe should configure one limited linear axis"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("BallSocketRecipeConfigured"), true, TEXT("Ball-socket constraint recipe should configure angular limits"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("FixedRecipeConfigured"), true, TEXT("Fixed constraint recipe should lock all linear and angular axes"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("DriveTargetsConfigured"), true, TEXT("Constraint linear drive target should be configurable from AS"))));
	}
};

TEST_CASE("AngelscriptBind.Game.PhysicsConstraintHarnessCoverage.PhysicsConstraintComponentSettings", "[Game][PhysicsConstraintHarnessCoverage]")
{
	FBindFixture_RuntimePhysicsConstraintHarnessCoverageTests_PhysicsConstraintHarnessCoverage_0 FixtureInstance;
	FixtureInstance.PhysicsConstraintComponentSettings();
}
TEST_CASE("AngelscriptBind.Game.PhysicsConstraintHarnessCoverage.PhysicsConstraintPresetRecipes", "[Game][PhysicsConstraintHarnessCoverage]")
{
	FBindFixture_RuntimePhysicsConstraintHarnessCoverageTests_PhysicsConstraintHarnessCoverage_0 FixtureInstance;
	FixtureInstance.PhysicsConstraintPresetRecipes();
}

}
#endif
