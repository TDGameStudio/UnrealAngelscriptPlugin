#include "BindTestHarness.h"
#include "Game/HeadlessGameWorld.h"
#include "Bindings/RuntimeScriptClassCoverageUtils.h"
#include "Bindings/RuntimeBoundValueTestInvokers.h"
#include "Bindings/RuntimeTestPropertyPaths.h"
#include "Engine/EngineTypes.h"
#include "Components/SphereComponent.h"
#include "Engine/OverlapResult.h"
#include "GameFramework/Actor.h"
#include "UObject/UObjectGlobals.h"
#if WITH_ANGELSCRIPT_TESTS
namespace PhysicsWorldQueryCoveragePrivate
{
using namespace ScriptClassCoverageUtils;
using namespace ScriptClassCoverageUtils::AngelscriptFunctionalTestUtils;
using namespace AngelscriptTestPropertyPaths;
struct FFunctionInvoker : AngelscriptBoundValueTest::FBoundValueUFunctionInvoker
{
    FFunctionInvoker(FAutomationTestBase& Test,UObject* Object,FName Name)
        :FBoundValueUFunctionInvoker(Test,Object,*Name.ToString()){}
};
struct FBindFixture_RuntimePhysicsWorldQueryCoverageTests_PhysicsWorldQueryCoverage_0 : ::AngelscriptBindTest::FBindTestFixtureBase
{
	using PhysicsWorldQueryCoverage = FBindFixture_RuntimePhysicsWorldQueryCoverageTests_PhysicsWorldQueryCoverage_0;

	void TraceOperations()
	{
		FCurrentScriptClassRuntime Fixture(*TestRunner);auto* EnginePtr=Fixture.Start();
        ASSERT_THAT(IsNotNull(EnginePtr));if(!EnginePtr)return;
        FAngelscriptEngine& Engine=*EnginePtr;
		FAngelscriptEngineScope Scope(Engine);

		static const FName ModuleName(TEXT("ASCoveragePhysics_Trace"));
		ON_SCOPE_EXIT
		{
			Engine.DiscardModule(*ModuleName.ToString());
		};

		UClass* ScriptClass = CompileScriptModule(
			*TestRunner,
			Fixture,
			ModuleName,
			TEXT("ASCoveragePhysicsTrace.as"),
			ScriptClassCoverageUtils::NormalizeInlineASSource(TEXT(R"AS(
			UCLASS()
			class ACoveragePhysicsTraceActor : AActor
			{
				UPROPERTY(DefaultComponent, RootComponent)
				USphereComponent Sphere;

				UPROPERTY()
				bool LineTraceByChannelExecuted = false;

				UPROPERTY()
				bool SweepSphereByChannelExecuted = false;

				UPROPERTY()
				bool SweepBoxByChannelExecuted = false;

				UPROPERTY()
				bool SweepCapsuleByChannelExecuted = false;

				UPROPERTY()
				bool LowLevelTraceParamsConfigured = false;

				UPROPERTY()
				bool LowLevelResponseParamsConfigured = false;

				UPROPERTY()
				bool LowLevelLineTraceCalled = false;

				UPROPERTY()
				bool LowLevelLineTraceMultiCalled = false;

				UPROPERTY()
				bool LowLevelSweepCalled = false;

				UPROPERTY()
				bool LowLevelOverlapCalled = false;

				UPROPERTY()
				bool TraceOutputsInitialized = false;

				UPROPERTY()
				bool CollisionShapesRoundTripped = false;

				UPROPERTY()
				int IgnoredActorCount = 0;

				UPROPERTY()
				FHitResult LineTraceResult;

				UPROPERTY()
				TArray<FHitResult> MultiTraceResults;

				UFUNCTION(BlueprintOverride)
				void BeginPlay()
				{
					FVector Start = GetActorLocation();
					FVector End = Start + FVector(0, 0, -1000);

					FHitResult Hit;
					FCollisionQueryParams DefaultQueryParams(FName("CoverageTraceKismetReplacement"), true, this);
					FCollisionResponseParams DefaultResponseParams(ECollisionResponse::ECR_Block);

					GetWorld().LineTraceSingleByChannel(
						Hit, Start, End, ECollisionChannel::ECC_Visibility, DefaultQueryParams, DefaultResponseParams);
					LineTraceByChannelExecuted = true;
					LineTraceResult = Hit;

					GetWorld().SweepSingleByChannel(
						Hit, Start, End, FQuat::Identity, ECollisionChannel::ECC_Visibility, FCollisionShape::MakeSphere(50.0f), DefaultQueryParams, DefaultResponseParams);
					SweepSphereByChannelExecuted = true;

					GetWorld().SweepSingleByChannel(
						Hit, Start, End, FQuat::Identity, ECollisionChannel::ECC_Visibility, FCollisionShape::MakeBox(FVector(50, 50, 50)), DefaultQueryParams, DefaultResponseParams);
					SweepBoxByChannelExecuted = true;

					GetWorld().SweepSingleByChannel(
						Hit, Start, End, FQuat::Identity, ECollisionChannel::ECC_Visibility, FCollisionShape::MakeCapsule(50.0f, 100.0f), DefaultQueryParams, DefaultResponseParams);
					SweepCapsuleByChannelExecuted = true;

					FCollisionQueryParams QueryParams(FName("CoverageTraceParams"), true, this);
					QueryParams.TraceTag = FName("CoverageTraceTag");
					QueryParams.bTraceComplex = true;
					QueryParams.bReturnPhysicalMaterial = true;
					QueryParams.bReturnFaceIndex = true;
					QueryParams.AddIgnoredActor(this);

					TArray<AActor> IgnoredActors;
					IgnoredActors.Add(this);
					QueryParams.AddIgnoredActors(IgnoredActors);
					IgnoredActorCount = QueryParams.GetIgnoredActors().Num();
					LowLevelTraceParamsConfigured =
						QueryParams.TraceTag == FName("CoverageTraceTag")
						&& QueryParams.bTraceComplex
						&& QueryParams.bReturnPhysicalMaterial
						&& QueryParams.bReturnFaceIndex
						&& IgnoredActorCount > 0;

					FCollisionResponseParams ResponseParams(ECollisionResponse::ECR_Block);
					LowLevelResponseParamsConfigured = true;

					FHitResult ChannelHit;
					GetWorld().LineTraceSingleByChannel(ChannelHit, Start, End, ECollisionChannel::ECC_Visibility, QueryParams, ResponseParams);
					LowLevelLineTraceCalled = true;

					TArray<FHitResult> ChannelHits;
					GetWorld().LineTraceMultiByChannel(ChannelHits, Start, End, ECollisionChannel::ECC_Visibility, QueryParams, ResponseParams);
					LowLevelLineTraceMultiCalled = true;

					FCollisionShape SweepShape = FCollisionShape::MakeSphere(25.0f);
					GetWorld().SweepSingleByChannel(ChannelHit, Start, End, FQuat::Identity, ECollisionChannel::ECC_Visibility, SweepShape, QueryParams, ResponseParams);
					LowLevelSweepCalled = true;

					TArray<FOverlapResult> Overlaps;
					GetWorld().OverlapMultiByChannel(Overlaps, Start, FQuat::Identity, ECollisionChannel::ECC_Visibility, SweepShape, QueryParams, ResponseParams);
					LowLevelOverlapCalled = true;

					FCollisionShape BoxShape = FCollisionShape::MakeBox(FVector(10.0f, 20.0f, 30.0f));
					FCollisionShape SphereShape = FCollisionShape::MakeSphere(35.0f);
					FCollisionShape CapsuleShape = FCollisionShape::MakeCapsule(12.0f, 40.0f);
					CollisionShapesRoundTripped =
						BoxShape.IsBox()
						&& BoxShape.GetBox().Equals(FVector(10.0f, 20.0f, 30.0f), 0.01f)
						&& SphereShape.IsSphere()
						&& SphereShape.GetSphereRadius() > 34.9f
						&& CapsuleShape.IsCapsule()
						&& CapsuleShape.GetCapsuleRadius() > 11.9f
						&& CapsuleShape.GetCapsuleHalfHeight() > 39.9f;

					TraceOutputsInitialized = ChannelHits.Num() >= 0 && Overlaps.Num() >= 0;
				}
			}
			)AS")),
			TEXT("ACoveragePhysicsTraceActor"));

		ASSERT_THAT(IsNotNull(ScriptClass, TEXT("Trace operations actor should compile")));
		if (ScriptClass == nullptr)
		{
			return;
		}

		FActorTestSpawner Spawner;
		Spawner.InitializeGameSubsystems();
		AActor* Actor = SpawnScriptActor(*TestRunner, Spawner, ScriptClass);
		ASSERT_THAT(IsNotNull(Actor, TEXT("Trace operations actor should spawn")));
		if (Actor == nullptr)
		{
			return;
		}
		BeginPlayActor(Engine, *Actor);

		// Verify trace calls executed (results depend on world setup)
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("LineTraceByChannelExecuted"), true, TEXT("LineTraceSingleByChannel should execute"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("SweepSphereByChannelExecuted"), true, TEXT("Sphere SweepSingleByChannel should execute"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("SweepBoxByChannelExecuted"), true, TEXT("Box SweepSingleByChannel should execute"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("SweepCapsuleByChannelExecuted"), true, TEXT("Capsule SweepSingleByChannel should execute"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("LowLevelTraceParamsConfigured"), true, TEXT("FCollisionQueryParams fields should be configured"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("LowLevelResponseParamsConfigured"), true, TEXT("FCollisionResponseParams should be constructed"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("LowLevelLineTraceCalled"), true, TEXT("LineTraceSingleByChannel should be called"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("LowLevelLineTraceMultiCalled"), true, TEXT("LineTraceMultiByChannel should be called"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("LowLevelSweepCalled"), true, TEXT("SweepSingleByChannel should be called"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("LowLevelOverlapCalled"), true, TEXT("OverlapMultiByChannel should be called"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("TraceOutputsInitialized"), true, TEXT("Trace and overlap output arrays should be initialized"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("CollisionShapesRoundTripped"), true, TEXT("Collision shape factories and accessors should round-trip"))));
	}

	void OverlapDetection()
	{
		FCurrentScriptClassRuntime Fixture(*TestRunner);auto* EnginePtr=Fixture.Start();
        ASSERT_THAT(IsNotNull(EnginePtr));if(!EnginePtr)return;
        FAngelscriptEngine& Engine=*EnginePtr;
		FAngelscriptEngineScope Scope(Engine);

		static const FName ModuleName(TEXT("ASCoveragePhysics_Overlap"));
		ON_SCOPE_EXIT
		{
			Engine.DiscardModule(*ModuleName.ToString());
		};

		UClass* ScriptClass = CompileScriptModule(
			*TestRunner,
			Fixture,
			ModuleName,
			TEXT("ASCoveragePhysicsOverlap.as"),
			ScriptClassCoverageUtils::NormalizeInlineASSource(TEXT(R"AS(
			UCLASS()
			class ACoveragePhysicsOverlapActor : AActor
			{
				UPROPERTY(DefaultComponent, RootComponent)
				USphereComponent Sphere;

				UPROPERTY()
				bool SphereOverlapByChannelExecuted = false;

				UPROPERTY()
				bool BoxOverlapByChannelExecuted = false;

				UPROPERTY()
				bool CapsuleOverlapByChannelExecuted = false;

				UPROPERTY()
				int SphereOverlapCount = 0;

				UFUNCTION(BlueprintOverride)
				void BeginPlay()
				{
					FVector Location = GetActorLocation();
					FCollisionQueryParams QueryParams(FName("CoverageOverlapParams"), false, this);
					FCollisionResponseParams ResponseParams(ECollisionResponse::ECR_Overlap);

					TArray<FOverlapResult> OutOverlaps;
					GetWorld().OverlapMultiByChannel(
						OutOverlaps, Location, FQuat::Identity, ECollisionChannel::ECC_WorldDynamic,
						FCollisionShape::MakeSphere(500.0f), QueryParams, ResponseParams);
					SphereOverlapByChannelExecuted = true;
					SphereOverlapCount = OutOverlaps.Num();

					GetWorld().OverlapMultiByChannel(
						OutOverlaps, Location, FQuat::Identity, ECollisionChannel::ECC_WorldDynamic,
						FCollisionShape::MakeBox(FVector(100, 100, 100)), QueryParams, ResponseParams);
					BoxOverlapByChannelExecuted = true;

					GetWorld().OverlapMultiByChannel(
						OutOverlaps, Location, FQuat::Identity, ECollisionChannel::ECC_WorldDynamic,
						FCollisionShape::MakeCapsule(50.0f, 100.0f), QueryParams, ResponseParams);
					CapsuleOverlapByChannelExecuted = true;
				}
			}
			)AS")),
			TEXT("ACoveragePhysicsOverlapActor"));

		ASSERT_THAT(IsNotNull(ScriptClass, TEXT("Overlap detection actor should compile")));
		if (ScriptClass == nullptr)
		{
			return;
		}

		FActorTestSpawner Spawner;
		Spawner.InitializeGameSubsystems();
		AActor* Actor = SpawnScriptActor(*TestRunner, Spawner, ScriptClass);
		ASSERT_THAT(IsNotNull(Actor, TEXT("Overlap detection actor should spawn")));
		if (Actor == nullptr)
		{
			return;
		}
		BeginPlayActor(Engine, *Actor);

		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("SphereOverlapByChannelExecuted"), true, TEXT("Sphere OverlapMultiByChannel should execute"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("BoxOverlapByChannelExecuted"), true, TEXT("Box OverlapMultiByChannel should execute"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("CapsuleOverlapByChannelExecuted"), true, TEXT("Capsule OverlapMultiByChannel should execute"))));
	}

	void TraceObjectProfileAndSweepVariants()
	{
		FCurrentScriptClassRuntime Fixture(*TestRunner);auto* EnginePtr=Fixture.Start();
        ASSERT_THAT(IsNotNull(EnginePtr));if(!EnginePtr)return;
        FAngelscriptEngine& Engine=*EnginePtr;
		FAngelscriptEngineScope Scope(Engine);

		static const FName ModuleName(TEXT("ASCoveragePhysics_TraceVariants"));
		ON_SCOPE_EXIT
		{
			Engine.DiscardModule(*ModuleName.ToString());
		};

		UClass* ScriptClass = CompileScriptModule(
			*TestRunner,
			Fixture,
			ModuleName,
			TEXT("ASCoveragePhysicsTraceVariants.as"),
			ScriptClassCoverageUtils::NormalizeInlineASSource(TEXT(R"AS(
			UCLASS()
			class ACoveragePhysicsTraceVariantActor : AActor
			{
				UPROPERTY(DefaultComponent, RootComponent)
				USphereComponent Sphere;

				UPROPERTY()
				bool ObjectTraceCallsExecuted = false;

				UPROPERTY()
				bool ProfileTraceCallsExecuted = false;

				UPROPERTY()
				bool SweepMultiCallsExecuted = false;

				UPROPERTY()
				bool OverlapTestCallsExecuted = false;

				UPROPERTY()
				bool ComponentQueryCallsExecuted = false;

				UPROPERTY()
				bool SweepSingleVariantsExecuted = false;

				UPROPERTY()
				bool OverlapMultiVariantsExecuted = false;

				UFUNCTION(BlueprintOverride)
				void BeginPlay()
				{
					FVector Start = GetActorLocation();
					FVector End = Start + FVector(10.0f, 0.0f, 0.0f);
					FCollisionQueryParams QueryParams(FName("CoverageTraceVariant"), false, this);
					QueryParams.AddIgnoredActor(this);
					FCollisionShape SphereShape = FCollisionShape::MakeSphere(8.0f);
					FCollisionObjectQueryParams ObjectQueryParams;
					ObjectQueryParams.AddObjectTypesToQuery(ECollisionChannel::ECC_WorldDynamic);

					FHitResult Hit;
					TArray<FHitResult> Hits;
					TArray<FOverlapResult> Overlaps;

					GetWorld().LineTraceTestByObjectType(Start, End, ObjectQueryParams, QueryParams);
					GetWorld().LineTraceSingleByObjectType(Hit, Start, End, ObjectQueryParams, QueryParams);
					GetWorld().LineTraceMultiByObjectType(Hits, Start, End, ObjectQueryParams, QueryParams);
					ObjectTraceCallsExecuted = ObjectQueryParams.IsValid();

					GetWorld().LineTraceTestByProfile(Start, End, FName("BlockAll"), QueryParams);
					GetWorld().LineTraceSingleByProfile(Hit, Start, End, FName("BlockAll"), QueryParams);
					GetWorld().LineTraceMultiByProfile(Hits, Start, End, FName("BlockAll"), QueryParams);
					GetWorld().SweepSingleByProfile(Hit, Start, End, FQuat::Identity, FName("BlockAll"), SphereShape, QueryParams);
					GetWorld().SweepMultiByProfile(Hits, Start, End, FQuat::Identity, FName("BlockAll"), SphereShape, QueryParams);
					GetWorld().OverlapMultiByProfile(Overlaps, Start, FQuat::Identity, FName("OverlapAll"), SphereShape, QueryParams);
					ProfileTraceCallsExecuted = true;

					GetWorld().SweepTestByChannel(Start, End, FQuat::Identity, ECollisionChannel::ECC_Visibility, SphereShape, QueryParams);
					GetWorld().SweepTestByObjectType(Start, End, FQuat::Identity, ObjectQueryParams, SphereShape, QueryParams);
					GetWorld().SweepSingleByChannel(Hit, Start, End, FQuat::Identity, ECollisionChannel::ECC_Visibility, SphereShape, QueryParams);
					GetWorld().SweepSingleByObjectType(Hit, Start, End, FQuat::Identity, ObjectQueryParams, SphereShape, QueryParams);
					GetWorld().SweepSingleByProfile(Hit, Start, End, FQuat::Identity, FName("BlockAll"), SphereShape, QueryParams);
					GetWorld().SweepMultiByChannel(Hits, Start, End, FQuat::Identity, ECollisionChannel::ECC_Visibility, SphereShape, QueryParams);
					GetWorld().SweepMultiByObjectType(Hits, Start, End, FQuat::Identity, ObjectQueryParams, SphereShape, QueryParams);
					GetWorld().SweepMultiByProfile(Hits, Start, End, FQuat::Identity, FName("BlockAll"), SphereShape, QueryParams);
					SweepSingleVariantsExecuted = true;
					SweepMultiCallsExecuted = true;

					GetWorld().OverlapBlockingTestByChannel(Start, FQuat::Identity, ECollisionChannel::ECC_Visibility, SphereShape, QueryParams);
					GetWorld().OverlapAnyTestByChannel(Start, FQuat::Identity, ECollisionChannel::ECC_Visibility, SphereShape, QueryParams);
					GetWorld().OverlapAnyTestByObjectType(Start, FQuat::Identity, ObjectQueryParams, SphereShape, QueryParams);
					GetWorld().OverlapBlockingTestByProfile(Start, FQuat::Identity, FName("BlockAll"), SphereShape, QueryParams);
					GetWorld().OverlapAnyTestByProfile(Start, FQuat::Identity, FName("OverlapAll"), SphereShape, QueryParams);
					GetWorld().OverlapMultiByChannel(Overlaps, Start, FQuat::Identity, ECollisionChannel::ECC_Visibility, SphereShape, QueryParams);
					GetWorld().OverlapMultiByObjectType(Overlaps, Start, FQuat::Identity, ObjectQueryParams, SphereShape, QueryParams);
					GetWorld().OverlapMultiByProfile(Overlaps, Start, FQuat::Identity, FName("OverlapAll"), SphereShape, QueryParams);
					OverlapMultiVariantsExecuted = true;
					OverlapTestCallsExecuted = true;

					FComponentQueryParams ComponentQueryParams(FName("CoverageComponentTraceVariant"), this, FCollisionEnabledMask(ECollisionEnabled::QueryOnly));
					GetWorld().ComponentSweepMulti(Hits, Sphere, Start, End, FQuat::Identity, ComponentQueryParams);
					GetWorld().ComponentSweepMultiByChannel(Hits, Sphere, Start, End, FQuat::Identity, ECollisionChannel::ECC_Visibility, ComponentQueryParams);
					GetWorld().ComponentOverlapMulti(Overlaps, Sphere, Start, FQuat::Identity, ComponentQueryParams, ObjectQueryParams);
					GetWorld().ComponentOverlapMultiByChannel(Overlaps, Sphere, Start, FQuat::Identity, ECollisionChannel::ECC_Visibility, ComponentQueryParams, ObjectQueryParams);
					ComponentQueryCallsExecuted = true;
				}
			}
			)AS")),
			TEXT("ACoveragePhysicsTraceVariantActor"));

		ASSERT_THAT(IsNotNull(ScriptClass, TEXT("Trace variant actor should compile")));
		if (ScriptClass == nullptr)
		{
			return;
		}

		FActorTestSpawner Spawner;
		Spawner.InitializeGameSubsystems();
		AActor* Actor = SpawnScriptActor(*TestRunner, Spawner, ScriptClass);
		ASSERT_THAT(IsNotNull(Actor, TEXT("Trace variant actor should spawn")));
		if (Actor == nullptr)
		{
			return;
		}
		BeginPlayActor(Engine, *Actor);

		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("ObjectTraceCallsExecuted"), true, TEXT("Object-type trace calls should be AS-visible"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("ProfileTraceCallsExecuted"), true, TEXT("Profile trace calls should be AS-visible"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("SweepSingleVariantsExecuted"), true, TEXT("Sweep single channel/object/profile calls should be AS-visible"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("SweepMultiCallsExecuted"), true, TEXT("Sweep test/multi calls should be AS-visible"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("OverlapMultiVariantsExecuted"), true, TEXT("Overlap multi channel/object/profile calls should be AS-visible"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("OverlapTestCallsExecuted"), true, TEXT("Overlap test/object/profile calls should be AS-visible"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("ComponentQueryCallsExecuted"), true, TEXT("Component collision query calls should be AS-visible"))));
	}
};

TEST_CASE("AngelscriptBind.Game.PhysicsWorldQueryCoverage.TraceOperations", "[Game][PhysicsWorldQueryCoverage]")
{
	FBindFixture_RuntimePhysicsWorldQueryCoverageTests_PhysicsWorldQueryCoverage_0 FixtureInstance;
	FixtureInstance.TraceOperations();
}
TEST_CASE("AngelscriptBind.Game.PhysicsWorldQueryCoverage.OverlapDetection", "[Game][PhysicsWorldQueryCoverage]")
{
	FBindFixture_RuntimePhysicsWorldQueryCoverageTests_PhysicsWorldQueryCoverage_0 FixtureInstance;
	FixtureInstance.OverlapDetection();
}
TEST_CASE("AngelscriptBind.Game.PhysicsWorldQueryCoverage.TraceObjectProfileAndSweepVariants", "[Game][PhysicsWorldQueryCoverage]")
{
	FBindFixture_RuntimePhysicsWorldQueryCoverageTests_PhysicsWorldQueryCoverage_0 FixtureInstance;
	FixtureInstance.TraceObjectProfileAndSweepVariants();
}

}
#endif
