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
namespace PhysicsQueryHarnessCoveragePrivate
{
using namespace ScriptClassCoverageUtils;
using namespace ScriptClassCoverageUtils::AngelscriptFunctionalTestUtils;
using namespace AngelscriptTestPropertyPaths;
struct FFunctionInvoker : AngelscriptBoundValueTest::FBoundValueUFunctionInvoker
{
    FFunctionInvoker(FAutomationTestBase& Test,UObject* Object,FName Name)
        :FBoundValueUFunctionInvoker(Test,Object,*Name.ToString()){}
};
struct FBindFixture_RuntimePhysicsQueryHarnessCoverageTests_PhysicsQueryHarnessCoverage_0 : ::AngelscriptBindTest::FBindTestFixtureBase
{
	using PhysicsQueryHarnessCoverage = FBindFixture_RuntimePhysicsQueryHarnessCoverageTests_PhysicsQueryHarnessCoverage_0;

	void HitResultFields()
	{
		FCurrentScriptClassRuntime Fixture(*TestRunner);auto* EnginePtr=Fixture.Start();
        ASSERT_THAT(IsNotNull(EnginePtr));if(!EnginePtr)return;
        FAngelscriptEngine& Engine=*EnginePtr;
		FAngelscriptEngineScope Scope(Engine);

		static const FName ModuleName(TEXT("ASCoveragePhysics_HitResult"));
		ON_SCOPE_EXIT
		{
			Engine.DiscardModule(*ModuleName.ToString());
		};

		UClass* ScriptClass = CompileScriptModule(
			*TestRunner,
			Fixture,
			ModuleName,
			TEXT("ASCoveragePhysicsHitResult.as"),
			ScriptClassCoverageUtils::NormalizeInlineASSource(TEXT(R"AS(
			UCLASS()
			class ACoveragePhysicsHitResultActor : AActor
			{
				UPROPERTY(DefaultComponent, RootComponent)
				USphereComponent Sphere;

				UPROPERTY()
				bool HitResultFieldsAccessed = false;

				UPROPERTY()
				bool BlockingHitChecked = false;

				UPROPERTY()
				bool LocationChecked = false;

				UPROPERTY()
				bool NormalChecked = false;

				UPROPERTY()
				bool DistanceChecked = false;

				UPROPERTY()
				bool ActorChecked = false;

				UPROPERTY()
				bool ComponentChecked = false;

				UPROPERTY()
				bool ImpactPointChecked = false;

				UPROPERTY()
				bool ImpactNormalChecked = false;

				UPROPERTY()
				bool TimeChecked = false;

				UPROPERTY()
				bool BoneNameChecked = false;

				UPROPERTY()
				bool PhysMaterialChecked = false;

				UFUNCTION(BlueprintOverride)
				void BeginPlay()
				{
					FVector Start = GetActorLocation();
					FVector End = Start + FVector(0, 0, -1000);

					FHitResult Hit;
					FCollisionQueryParams QueryParams(FName("CoverageHitResultTrace"), true, this);
					FCollisionResponseParams ResponseParams(ECollisionResponse::ECR_Block);
					GetWorld().LineTraceSingleByChannel(Hit, Start, End, ECollisionChannel::ECC_Visibility, QueryParams, ResponseParams);

					// Access FHitResult fields
					FHitResult ManualHit(this, Sphere, FVector(10, 20, 30), FVector(0, 0, 1));
					ManualHit.SetbBlockingHit(true);
					ManualHit.SetActor(this);
					ManualHit.SetComponent(Sphere);
					ManualHit.Distance = 123.0f;
					ManualHit.Time = 0.5f;
					ManualHit.ImpactPoint = FVector(11, 22, 33);
					ManualHit.ImpactNormal = FVector(0, 1, 0);
					ManualHit.BoneName = FName("CoverageBone");
					ManualHit.SetPhysMaterial(nullptr);

					BlockingHitChecked = ManualHit.GetbBlockingHit();
					ActorChecked = (ManualHit.GetActor() == this);
					ComponentChecked = (ManualHit.GetComponent() == Sphere);

					LocationChecked = ManualHit.Location.Equals(FVector(10, 20, 30), 0.01f);
					NormalChecked = ManualHit.Normal.Equals(FVector(0, 0, 1), 0.01f);

					DistanceChecked = (ManualHit.Distance > 122.9f && ManualHit.Distance < 123.1f);
					ImpactPointChecked = ManualHit.ImpactPoint.Equals(FVector(11, 22, 33), 0.01f);
					ImpactNormalChecked = ManualHit.ImpactNormal.Equals(FVector(0, 1, 0), 0.01f);
					TimeChecked = (ManualHit.Time > 0.49f && ManualHit.Time < 0.51f);
					BoneNameChecked = (ManualHit.BoneName == FName("CoverageBone"));
					PhysMaterialChecked = (ManualHit.GetPhysMaterial() == nullptr);

					FVector ImpactPt = Hit.ImpactPoint;
					FVector ImpactNorm = Hit.ImpactNormal;
					float Time = Hit.Time;
					FName BoneName = Hit.BoneName;

					HitResultFieldsAccessed = true;
				}
			}
			)AS")),
			TEXT("ACoveragePhysicsHitResultActor"));

		ASSERT_THAT(IsNotNull(ScriptClass, TEXT("HitResult fields actor should compile")));
		if (ScriptClass == nullptr)
		{
			return;
		}

		FActorTestSpawner Spawner;
		Spawner.InitializeGameSubsystems();
		AActor* Actor = SpawnScriptActor(*TestRunner, Spawner, ScriptClass);
		ASSERT_THAT(IsNotNull(Actor, TEXT("HitResult fields actor should spawn")));
		if (Actor == nullptr)
		{
			return;
		}
		BeginPlayActor(Engine, *Actor);

		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("HitResultFieldsAccessed"), true, TEXT("HitResult fields should be accessed"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("BlockingHitChecked"), true, TEXT("BlockingHit field should be checked"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("ActorChecked"), true, TEXT("HitResult actor accessor should round-trip"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("ComponentChecked"), true, TEXT("HitResult component accessor should round-trip"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("LocationChecked"), true, TEXT("Location field should be checked"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("NormalChecked"), true, TEXT("Normal field should be checked"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("DistanceChecked"), true, TEXT("Distance field should be checked"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("ImpactPointChecked"), true, TEXT("ImpactPoint field should be checked"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("ImpactNormalChecked"), true, TEXT("ImpactNormal field should be checked"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("TimeChecked"), true, TEXT("Time field should be checked"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("BoneNameChecked"), true, TEXT("BoneName field should be checked"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("PhysMaterialChecked"), true, TEXT("PhysMaterial accessor should be checked"))));
	}

	void CollisionQueryParameterContainers()
	{
		FCurrentScriptClassRuntime Fixture(*TestRunner);auto* EnginePtr=Fixture.Start();
        ASSERT_THAT(IsNotNull(EnginePtr));if(!EnginePtr)return;
        FAngelscriptEngine& Engine=*EnginePtr;
		FAngelscriptEngineScope Scope(Engine);

		static const FName ModuleName(TEXT("ASCoveragePhysics_QueryParameterContainers"));
		ON_SCOPE_EXIT
		{
			Engine.DiscardModule(*ModuleName.ToString());
		};

		UClass* ScriptClass = CompileScriptModule(
			*TestRunner,
			Fixture,
			ModuleName,
			TEXT("ASCoveragePhysicsQueryParameterContainers.as"),
			ScriptClassCoverageUtils::NormalizeInlineASSource(TEXT(R"AS(
			UCLASS()
			class ACoveragePhysicsQueryParameterActor : AActor
			{
				UPROPERTY(DefaultComponent, RootComponent)
				USphereComponent Sphere;

				UPROPERTY()
				bool QueryParamsRoundTripped = false;

				UPROPERTY()
				bool ComponentQueryParamsRoundTripped = false;

				UPROPERTY()
				bool ObjectQueryParamsRoundTripped = false;

				UPROPERTY()
				bool ResponseParamsRoundTripped = false;

				UPROPERTY()
				bool CollisionEnabledMaskRoundTripped = false;

				UFUNCTION(BlueprintOverride)
				void BeginPlay()
				{
					FCollisionQueryParams QueryParams(FName("CoverageQueryContainer"), true, this);
					QueryParams.OwnerTag = FName("CoverageOwner");
					QueryParams.bFindInitialOverlaps = true;
					QueryParams.bIgnoreBlocks = false;
					QueryParams.bIgnoreTouches = false;
					QueryParams.bSkipNarrowPhase = false;
					QueryParams.MobilityType = EQueryMobilityType::Dynamic;
					QueryParams.AddIgnoredComponent(Sphere);

					TArray<UPrimitiveComponent> IgnoredComponents;
					IgnoredComponents.Add(Sphere);
					QueryParams.AddIgnoredComponents(IgnoredComponents);

					QueryParamsRoundTripped =
						QueryParams.TraceTag == FName("CoverageQueryContainer")
						&& QueryParams.OwnerTag == FName("CoverageOwner")
						&& QueryParams.bTraceComplex
						&& QueryParams.bFindInitialOverlaps
						&& QueryParams.MobilityType == EQueryMobilityType::Dynamic
						&& QueryParams.GetIgnoredComponents().Num() > 0
						&& QueryParams.ToString().Len() > 0;

					FCollisionEnabledMask QueryOnlyMask(ECollisionEnabled::QueryOnly);
					CollisionEnabledMaskRoundTripped = QueryOnlyMask.Bits != 0;

					FComponentQueryParams ComponentParams(FName("CoverageComponentQuery"), this, QueryOnlyMask);
					ComponentParams.TraceTag = FName("CoverageComponentTrace");
					ComponentParams.ShapeCollisionMask = QueryOnlyMask;
					ComponentParams.AddIgnoredComponent(Sphere);
					ComponentQueryParamsRoundTripped =
						ComponentParams.TraceTag == FName("CoverageComponentTrace")
						&& ComponentParams.ShapeCollisionMask.Bits == QueryOnlyMask.Bits
						&& ComponentParams.GetIgnoredComponents().Num() > 0;

					FCollisionObjectQueryParams ObjectParams(ECollisionObjectQueryInitType::AllDynamicObjects);
					ObjectParams.AddObjectTypesToQuery(ECollisionChannel::ECC_PhysicsBody);
					ObjectParams.RemoveObjectTypesToQuery(ECollisionChannel::ECC_PhysicsBody);
					ObjectParams.SetObjectTypesToQuery(ObjectParams.GetObjectTypesToQuery());
					ObjectQueryParamsRoundTripped = ObjectParams.IsValid() && ObjectParams.GetQueryBitfield64() != 0;

					FCollisionResponseParams BlockResponses(ECollisionResponse::ECR_Block);
					ResponseParamsRoundTripped = true;
				}
			}
			)AS")),
			TEXT("ACoveragePhysicsQueryParameterActor"));

		ASSERT_THAT(IsNotNull(ScriptClass, TEXT("Collision query parameter actor should compile")));
		if (ScriptClass == nullptr)
		{
			return;
		}

		FActorTestSpawner Spawner;
		Spawner.InitializeGameSubsystems();
		AActor* Actor = SpawnScriptActor(*TestRunner, Spawner, ScriptClass);
		ASSERT_THAT(IsNotNull(Actor, TEXT("Collision query parameter actor should spawn")));
		if (Actor == nullptr)
		{
			return;
		}
		BeginPlayActor(Engine, *Actor);

		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("QueryParamsRoundTripped"), true, TEXT("FCollisionQueryParams fields and ignore lists should round-trip"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("ComponentQueryParamsRoundTripped"), true, TEXT("FComponentQueryParams fields should round-trip"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("ObjectQueryParamsRoundTripped"), true, TEXT("FCollisionObjectQueryParams should round-trip"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("ResponseParamsRoundTripped"), true, TEXT("FCollisionResponseParams should be constructible"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("CollisionEnabledMaskRoundTripped"), true, TEXT("FCollisionEnabledMask should be constructible"))));
	}

	void CollisionChannelMatrix()
	{
		FCurrentScriptClassRuntime Fixture(*TestRunner);auto* EnginePtr=Fixture.Start();
        ASSERT_THAT(IsNotNull(EnginePtr));if(!EnginePtr)return;
        FAngelscriptEngine& Engine=*EnginePtr;
		FAngelscriptEngineScope Scope(Engine);

		static const FName ModuleName(TEXT("ASCoveragePhysics_ChannelMatrix"));
		ON_SCOPE_EXIT
		{
			Engine.DiscardModule(*ModuleName.ToString());
		};

		UClass* ScriptClass = CompileScriptModule(
			*TestRunner,
			Fixture,
			ModuleName,
			TEXT("ASCoveragePhysicsChannelMatrix.as"),
			ScriptClassCoverageUtils::NormalizeInlineASSource(TEXT(R"AS(
			UCLASS()
			class ACoveragePhysicsChannelMatrixActor : AActor
			{
				UPROPERTY(DefaultComponent, RootComponent)
				USphereComponent Sphere;

				UPROPERTY()
				bool RemainingBuiltInChannelsRead = false;

				UPROPERTY()
				bool GameTraceChannelsRead = false;

				UPROPERTY()
				bool ObjectQueryParamsAcceptGameTraceChannel = false;

				UFUNCTION(BlueprintOverride)
				void BeginPlay()
				{
					int BuiltInChannelCount = 0;
					BuiltInChannelCount += int(ECollisionChannel::ECC_Vehicle) >= 0 ? 1 : 0;
					BuiltInChannelCount += int(ECollisionChannel::ECC_Destructible) >= 0 ? 1 : 0;
					RemainingBuiltInChannelsRead = (BuiltInChannelCount == 2);

					int GameChannelCount = 0;
					GameChannelCount += int(ECollisionChannel::ECC_GameTraceChannel1) > 0 ? 1 : 0;
					GameChannelCount += int(ECollisionChannel::ECC_GameTraceChannel2) > 0 ? 1 : 0;
					GameChannelCount += int(ECollisionChannel::ECC_GameTraceChannel3) > 0 ? 1 : 0;
					GameChannelCount += int(ECollisionChannel::ECC_GameTraceChannel4) > 0 ? 1 : 0;
					GameChannelCount += int(ECollisionChannel::ECC_GameTraceChannel5) > 0 ? 1 : 0;
					GameChannelCount += int(ECollisionChannel::ECC_GameTraceChannel6) > 0 ? 1 : 0;
					GameChannelCount += int(ECollisionChannel::ECC_GameTraceChannel7) > 0 ? 1 : 0;
					GameChannelCount += int(ECollisionChannel::ECC_GameTraceChannel8) > 0 ? 1 : 0;
					GameChannelCount += int(ECollisionChannel::ECC_GameTraceChannel9) > 0 ? 1 : 0;
					GameChannelCount += int(ECollisionChannel::ECC_GameTraceChannel10) > 0 ? 1 : 0;
					GameChannelCount += int(ECollisionChannel::ECC_GameTraceChannel11) > 0 ? 1 : 0;
					GameChannelCount += int(ECollisionChannel::ECC_GameTraceChannel12) > 0 ? 1 : 0;
					GameChannelCount += int(ECollisionChannel::ECC_GameTraceChannel13) > 0 ? 1 : 0;
					GameChannelCount += int(ECollisionChannel::ECC_GameTraceChannel14) > 0 ? 1 : 0;
					GameChannelCount += int(ECollisionChannel::ECC_GameTraceChannel15) > 0 ? 1 : 0;
					GameChannelCount += int(ECollisionChannel::ECC_GameTraceChannel16) > 0 ? 1 : 0;
					GameChannelCount += int(ECollisionChannel::ECC_GameTraceChannel17) > 0 ? 1 : 0;
					GameChannelCount += int(ECollisionChannel::ECC_GameTraceChannel18) > 0 ? 1 : 0;
					GameTraceChannelsRead = (GameChannelCount == 18);

					FCollisionObjectQueryParams ObjectQueryParams;
					ObjectQueryParams.AddObjectTypesToQuery(ECollisionChannel::ECC_GameTraceChannel1);
					ObjectQueryParams.AddObjectTypesToQuery(ECollisionChannel::ECC_GameTraceChannel18);
					ObjectQueryParamsAcceptGameTraceChannel = ObjectQueryParams.IsValid();
				}
			}
			)AS")),
			TEXT("ACoveragePhysicsChannelMatrixActor"));

		ASSERT_THAT(IsNotNull(ScriptClass, TEXT("Collision channel matrix actor should compile")));
		if (ScriptClass == nullptr)
		{
			return;
		}

		FActorTestSpawner Spawner;
		Spawner.InitializeGameSubsystems();
		AActor* Actor = SpawnScriptActor(*TestRunner, Spawner, ScriptClass);
		ASSERT_THAT(IsNotNull(Actor, TEXT("Collision channel matrix actor should spawn")));
		if (Actor == nullptr)
		{
			return;
		}
		BeginPlayActor(Engine, *Actor);

		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("RemainingBuiltInChannelsRead"), true, TEXT("Vehicle and Destructible channels should be readable"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("GameTraceChannelsRead"), true, TEXT("All game trace channels should be readable"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("ObjectQueryParamsAcceptGameTraceChannel"), true, TEXT("Object query params should accept AS-visible game trace channels"))));
	}
};

TEST_CASE("AngelscriptBind.Game.PhysicsQueryHarnessCoverage.HitResultFields", "[Game][PhysicsQueryHarnessCoverage]")
{
	FBindFixture_RuntimePhysicsQueryHarnessCoverageTests_PhysicsQueryHarnessCoverage_0 FixtureInstance;
	FixtureInstance.HitResultFields();
}
TEST_CASE("AngelscriptBind.Game.PhysicsQueryHarnessCoverage.CollisionQueryParameterContainers", "[Game][PhysicsQueryHarnessCoverage]")
{
	FBindFixture_RuntimePhysicsQueryHarnessCoverageTests_PhysicsQueryHarnessCoverage_0 FixtureInstance;
	FixtureInstance.CollisionQueryParameterContainers();
}
TEST_CASE("AngelscriptBind.Game.PhysicsQueryHarnessCoverage.CollisionChannelMatrix", "[Game][PhysicsQueryHarnessCoverage]")
{
	FBindFixture_RuntimePhysicsQueryHarnessCoverageTests_PhysicsQueryHarnessCoverage_0 FixtureInstance;
	FixtureInstance.CollisionChannelMatrix();
}

}
#endif
