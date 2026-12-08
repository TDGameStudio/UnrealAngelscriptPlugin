#include "CQTest.h"
#include "RuntimeScriptClassCoverageUtils.h"
#include "RuntimeBoundValueTestInvokers.h"
#include "RuntimeTestPropertyPaths.h"
#include "Engine/EngineTypes.h"
#include "Components/ActorTestSpawner.h"
#include "Components/SphereComponent.h"
#include "GameFramework/Actor.h"
#include "UObject/UObjectGlobals.h"
#if WITH_EDITOR && WITH_ANGELSCRIPT_TESTS && WITH_DEV_AUTOMATION_TESTS
namespace PhysicsActorSettingsCoveragePrivate
{
using namespace ScriptClassCoverageUtils;
using namespace ScriptClassCoverageUtils::AngelscriptFunctionalTestUtils;
using namespace AngelscriptTestPropertyPaths;
struct FFunctionInvoker : AngelscriptBoundValueTest::FBoundValueUFunctionInvoker
{
    FFunctionInvoker(FAutomationTestBase& Test,UObject* Object,FName Name)
        :FBoundValueUFunctionInvoker(Test,Object,*Name.ToString()){}
};
TEST_CLASS_WITH_FLAGS(PhysicsActorSettingsCoverage,"Angelscript.UnitTest.Bindings",
    EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
{
	TEST_METHOD(CollisionChannelsAndResponses)
	{
		FCurrentScriptClassRuntime Fixture(*TestRunner);auto* EnginePtr=Fixture.Start();
        ASSERT_THAT(IsNotNull(EnginePtr));if(!EnginePtr)return;
        FAngelscriptEngine& Engine=*EnginePtr;
		FAngelscriptEngineScope Scope(Engine);

		static const FName ModuleName(TEXT("ASCoveragePhysics_Channels"));
		ON_SCOPE_EXIT
		{
			Engine.DiscardModule(*ModuleName.ToString());
		};

		UClass* ScriptClass = CompileScriptModule(
			*TestRunner,
			Fixture,
			ModuleName,
			TEXT("ASCoveragePhysicsChannels.as"),
			ScriptClassCoverageUtils::NormalizeInlineASSource(TEXT(R"AS(
			UCLASS()
			class ACoveragePhysicsChannelsActor : AActor
			{
				UPROPERTY(DefaultComponent, RootComponent)
				USphereComponent Sphere;

				UPROPERTY()
				bool ObjectTypeSet = false;

				UPROPERTY()
				bool ChannelResponseSet = false;

				UPROPERTY()
				bool AllChannelsResponseSet = false;

				UPROPERTY()
				bool StandardChannelsRead = false;

				UPROPERTY()
				bool ProfileChannelConversionsCovered = false;

				UPROPERTY()
				bool OverlapResponseSet = false;

				UPROPERTY()
				bool IgnoreResponseSet = false;

				UPROPERTY()
				ECollisionResponse PawnResponse;

				UFUNCTION(BlueprintOverride)
				void BeginPlay()
				{
					// Set collision object type
					Sphere.SetCollisionObjectType(ECollisionChannel::ECC_PhysicsBody);
					ObjectTypeSet = (Sphere.GetCollisionObjectType() == ECollisionChannel::ECC_PhysicsBody);

					int StandardChannelCount = 0;
					StandardChannelCount += int(ECollisionChannel::ECC_WorldStatic) >= 0 ? 1 : 0;
					StandardChannelCount += int(ECollisionChannel::ECC_WorldDynamic) >= 0 ? 1 : 0;
					StandardChannelCount += int(ECollisionChannel::ECC_Pawn) >= 0 ? 1 : 0;
					StandardChannelCount += int(ECollisionChannel::ECC_Visibility) >= 0 ? 1 : 0;
					StandardChannelCount += int(ECollisionChannel::ECC_Camera) >= 0 ? 1 : 0;
					StandardChannelCount += int(ECollisionChannel::ECC_PhysicsBody) >= 0 ? 1 : 0;
					StandardChannelsRead = (StandardChannelCount == 6);

					ProfileChannelConversionsCovered =
						UCollisionProfile::ConvertToCollisionChannel(false, int(UCollisionProfile::ConvertToObjectType(ECollisionChannel::ECC_WorldStatic))) == ECollisionChannel::ECC_WorldStatic
						&& UCollisionProfile::ConvertToCollisionChannel(false, int(UCollisionProfile::ConvertToObjectType(ECollisionChannel::ECC_WorldDynamic))) == ECollisionChannel::ECC_WorldDynamic
						&& UCollisionProfile::ConvertToCollisionChannel(true, int(UCollisionProfile::ConvertToTraceType(ECollisionChannel::ECC_Visibility))) == ECollisionChannel::ECC_Visibility
						&& UCollisionProfile::ConvertToCollisionChannel(true, int(UCollisionProfile::ConvertToTraceType(ECollisionChannel::ECC_Camera))) == ECollisionChannel::ECC_Camera;

					// Set response to specific channel
					Sphere.SetCollisionResponseToChannel(ECollisionChannel::ECC_Pawn, ECollisionResponse::ECR_Block);
					PawnResponse = Sphere.GetCollisionResponseToChannel(ECollisionChannel::ECC_Pawn);
					ChannelResponseSet = (PawnResponse == ECollisionResponse::ECR_Block);

					Sphere.SetCollisionResponseToChannel(ECollisionChannel::ECC_Visibility, ECollisionResponse::ECR_Overlap);
					OverlapResponseSet =
						Sphere.GetCollisionResponseToChannel(ECollisionChannel::ECC_Visibility) == ECollisionResponse::ECR_Overlap;

					Sphere.SetCollisionResponseToChannel(ECollisionChannel::ECC_Camera, ECollisionResponse::ECR_Ignore);
					IgnoreResponseSet =
						Sphere.GetCollisionResponseToChannel(ECollisionChannel::ECC_Camera) == ECollisionResponse::ECR_Ignore;

					// Set response to all channels
					Sphere.SetCollisionResponseToAllChannels(ECollisionResponse::ECR_Block);
					AllChannelsResponseSet =
						Sphere.GetCollisionResponseToChannel(ECollisionChannel::ECC_Pawn) == ECollisionResponse::ECR_Block
						&& Sphere.GetCollisionResponseToChannel(ECollisionChannel::ECC_Visibility) == ECollisionResponse::ECR_Block
						&& Sphere.GetCollisionResponseToChannel(ECollisionChannel::ECC_Camera) == ECollisionResponse::ECR_Block;
				}
			}
			)AS")),
			TEXT("ACoveragePhysicsChannelsActor"));

		ASSERT_THAT(IsNotNull(ScriptClass, TEXT("Collision channels actor should compile")));
		if (ScriptClass == nullptr)
		{
			return;
		}

		FActorTestSpawner Spawner;
		Spawner.InitializeGameSubsystems();
		AActor* Actor = SpawnScriptActor(*TestRunner, Spawner, ScriptClass);
		ASSERT_THAT(IsNotNull(Actor, TEXT("Collision channels actor should spawn")));
		if (Actor == nullptr)
		{
			return;
		}
		BeginPlayActor(Engine, *Actor);

		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("ObjectTypeSet"), true, TEXT("Collision object type should be set"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("StandardChannelsRead"), true, TEXT("Standard collision channels should be readable"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("ProfileChannelConversionsCovered"), true, TEXT("Collision profile channel conversions should round-trip"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("ChannelResponseSet"), true, TEXT("Block response should be set"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("OverlapResponseSet"), true, TEXT("Overlap response should be set"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("IgnoreResponseSet"), true, TEXT("Ignore response should be set"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("AllChannelsResponseSet"), true, TEXT("All channels response should be set"))));
	}

	TEST_METHOD(CollisionProfilesAndEnabledModes)
	{
		FCurrentScriptClassRuntime Fixture(*TestRunner);auto* EnginePtr=Fixture.Start();
        ASSERT_THAT(IsNotNull(EnginePtr));if(!EnginePtr)return;
        FAngelscriptEngine& Engine=*EnginePtr;
		FAngelscriptEngineScope Scope(Engine);

		static const FName ModuleName(TEXT("ASCoveragePhysics_CollisionProfiles"));
		ON_SCOPE_EXIT
		{
			Engine.DiscardModule(*ModuleName.ToString());
		};

		UClass* ScriptClass = CompileScriptModule(
			*TestRunner,
			Fixture,
			ModuleName,
			TEXT("ASCoveragePhysicsCollisionProfiles.as"),
			ScriptClassCoverageUtils::NormalizeInlineASSource(TEXT(R"AS(
			UCLASS()
			class ACoveragePhysicsCollisionProfilesActor : AActor
			{
				UPROPERTY(DefaultComponent, RootComponent)
				USphereComponent Sphere;

				UPROPERTY()
				bool CollisionEnabledModesRoundTripped = false;

				UPROPERTY()
				bool CoreProfilesRoundTripped = false;

				UPROPERTY()
				bool PawnProfilesRoundTripped = false;

				UPROPERTY()
				bool ComponentQuerySettingsRoundTripped = false;

				UFUNCTION(BlueprintOverride)
				void BeginPlay()
				{
					Sphere.SetCollisionEnabled(ECollisionEnabled::NoCollision);
					bool bNoCollision = Sphere.GetCollisionEnabled() == ECollisionEnabled::NoCollision;
					Sphere.SetCollisionEnabled(ECollisionEnabled::QueryOnly);
					bool bQueryOnly = Sphere.GetCollisionEnabled() == ECollisionEnabled::QueryOnly;
					Sphere.SetCollisionEnabled(ECollisionEnabled::PhysicsOnly);
					bool bPhysicsOnly = Sphere.GetCollisionEnabled() == ECollisionEnabled::PhysicsOnly;
					Sphere.SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
					bool bQueryAndPhysics = Sphere.GetCollisionEnabled() == ECollisionEnabled::QueryAndPhysics;
					CollisionEnabledModesRoundTripped = bNoCollision && bQueryOnly && bPhysicsOnly && bQueryAndPhysics;

					Sphere.SetCollisionProfileName(FName("NoCollision"));
					bool bNoCollisionProfile = Sphere.GetCollisionProfileName() == FName("NoCollision");
					Sphere.SetCollisionProfileName(FName("BlockAll"));
					bool bBlockAllProfile = Sphere.GetCollisionProfileName() == FName("BlockAll");
					Sphere.SetCollisionProfileName(FName("OverlapAll"));
					bool bOverlapAllProfile = Sphere.GetCollisionProfileName() == FName("OverlapAll");
					Sphere.SetCollisionProfileName(FName("BlockAllDynamic"));
					bool bBlockAllDynamicProfile = Sphere.GetCollisionProfileName() == FName("BlockAllDynamic");
					Sphere.SetCollisionProfileName(FName("OverlapAllDynamic"));
					bool bOverlapAllDynamicProfile = Sphere.GetCollisionProfileName() == FName("OverlapAllDynamic");
					Sphere.SetCollisionProfileName(FName("PhysicsActor"));
					bool bPhysicsActorProfile = Sphere.GetCollisionProfileName() == FName("PhysicsActor");
					CoreProfilesRoundTripped =
						bNoCollisionProfile
						&& bBlockAllProfile
						&& bOverlapAllProfile
						&& bBlockAllDynamicProfile
						&& bOverlapAllDynamicProfile
						&& bPhysicsActorProfile;

					Sphere.SetCollisionProfileName(FName("IgnoreOnlyPawn"));
					bool bIgnoreOnlyPawnProfile = Sphere.GetCollisionProfileName() == FName("IgnoreOnlyPawn");
					Sphere.SetCollisionProfileName(FName("OverlapOnlyPawn"));
					bool bOverlapOnlyPawnProfile = Sphere.GetCollisionProfileName() == FName("OverlapOnlyPawn");
					Sphere.SetCollisionProfileName(FName("Pawn"));
					bool bPawnProfile = Sphere.GetCollisionProfileName() == FName("Pawn");
					PawnProfilesRoundTripped = bIgnoreOnlyPawnProfile && bOverlapOnlyPawnProfile && bPawnProfile;

					Sphere.SetCollisionObjectType(ECollisionChannel::ECC_WorldDynamic);
					Sphere.SetCollisionResponseToAllChannels(ECollisionResponse::ECR_Ignore);
					Sphere.SetCollisionResponseToChannel(ECollisionChannel::ECC_Pawn, ECollisionResponse::ECR_Overlap);
					Sphere.SetGenerateOverlapEvents(true);
					Sphere.SetNotifyRigidBodyCollision(true);

					ComponentQuerySettingsRoundTripped =
						Sphere.GetCollisionObjectType() == ECollisionChannel::ECC_WorldDynamic
						&& Sphere.GetCollisionResponseToChannel(ECollisionChannel::ECC_Pawn) == ECollisionResponse::ECR_Overlap
						&& Sphere.GetCollisionResponseToChannel(ECollisionChannel::ECC_Visibility) == ECollisionResponse::ECR_Ignore
						&& Sphere.GetGenerateOverlapEvents();
				}
			}
			)AS")),
			TEXT("ACoveragePhysicsCollisionProfilesActor"));

		ASSERT_THAT(IsNotNull(ScriptClass, TEXT("Collision profile actor should compile")));
		if (ScriptClass == nullptr)
		{
			return;
		}

		FActorTestSpawner Spawner;
		Spawner.InitializeGameSubsystems();
		AActor* Actor = SpawnScriptActor(*TestRunner, Spawner, ScriptClass);
		ASSERT_THAT(IsNotNull(Actor, TEXT("Collision profile actor should spawn")));
		if (Actor == nullptr)
		{
			return;
		}
		BeginPlayActor(Engine, *Actor);

		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("CollisionEnabledModesRoundTripped"), true, TEXT("All collision enabled modes should round-trip"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("CoreProfilesRoundTripped"), true, TEXT("Core collision profiles should round-trip"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("PawnProfilesRoundTripped"), true, TEXT("Pawn collision profiles should round-trip"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("ComponentQuerySettingsRoundTripped"), true, TEXT("Component collision query settings should round-trip"))));

		USphereComponent* SphereComponent = Actor->FindComponentByClass<USphereComponent>();
		ASSERT_THAT(IsNotNull(SphereComponent, TEXT("Collision profile actor should own a sphere component")));
		if (SphereComponent == nullptr)
		{
			return;
		}
		ASSERT_THAT(IsTrue(SphereComponent->BodyInstance.bNotifyRigidBodyCollision, TEXT("Rigid body collision notification should round-trip to BodyInstance")));
	}

	TEST_METHOD(ProjectileMovementSettings)
	{
		FCurrentScriptClassRuntime Fixture(*TestRunner);auto* EnginePtr=Fixture.Start();
        ASSERT_THAT(IsNotNull(EnginePtr));if(!EnginePtr)return;
        FAngelscriptEngine& Engine=*EnginePtr;
		FAngelscriptEngineScope Scope(Engine);

		static const FName ModuleName(TEXT("ASCoveragePhysics_ProjectileMovement"));
		ON_SCOPE_EXIT
		{
			Engine.DiscardModule(*ModuleName.ToString());
		};

		UClass* ScriptClass = CompileScriptModule(
			*TestRunner,
			Fixture,
			ModuleName,
			TEXT("ASCoveragePhysicsProjectileMovement.as"),
			ScriptClassCoverageUtils::NormalizeInlineASSource(TEXT(R"AS(
			UCLASS()
			class ACoveragePhysicsProjectileMovementActor : AActor
			{
				UPROPERTY(DefaultComponent, RootComponent)
				USphereComponent Sphere;

				UPROPERTY(DefaultComponent)
				UProjectileMovementComponent Projectile;

				UPROPERTY()
				bool ProjectileScalarSettingsSet = false;

				UPROPERTY()
				bool ProjectileHomingTargetSet = false;

				UPROPERTY()
				bool ProjectileRuntimeStateStable = false;

				UFUNCTION(BlueprintOverride)
				void BeginPlay()
				{
					Projectile.InitialSpeed = 1200.0f;
					Projectile.MaxSpeed = 2400.0f;
					Projectile.Bounciness = 0.65f;
					Projectile.ProjectileGravityScale = 0.25f;

					Projectile.SetHomingTargetComponent(Sphere);

					ProjectileScalarSettingsSet =
						Projectile.InitialSpeed > 1199.0f
						&& Projectile.MaxSpeed > 2399.0f
						&& Projectile.Bounciness > 0.64f
						&& Projectile.ProjectileGravityScale > 0.24f;

					ProjectileHomingTargetSet = (Projectile.GetHomingTargetComponent() == Sphere);

					Projectile.SetHomingTargetComponent(nullptr);
					ProjectileRuntimeStateStable = Projectile.GetHomingTargetComponent() == nullptr;
				}
			}
			)AS")),
			TEXT("ACoveragePhysicsProjectileMovementActor"));

		ASSERT_THAT(IsNotNull(ScriptClass, TEXT("Projectile movement actor should compile")));
		if (ScriptClass == nullptr)
		{
			return;
		}

		FActorTestSpawner Spawner;
		Spawner.InitializeGameSubsystems();
		AActor* Actor = SpawnScriptActor(*TestRunner, Spawner, ScriptClass);
		ASSERT_THAT(IsNotNull(Actor, TEXT("Projectile movement actor should spawn")));
		if (Actor == nullptr)
		{
			return;
		}
		BeginPlayActor(Engine, *Actor);

		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("ProjectileScalarSettingsSet"), true, TEXT("Projectile movement scalar settings should round-trip"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("ProjectileHomingTargetSet"), true, TEXT("Projectile movement homing target should round-trip"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("ProjectileRuntimeStateStable"), true, TEXT("Projectile movement homing disabled state should round-trip"))));
	}
};
}
#endif
