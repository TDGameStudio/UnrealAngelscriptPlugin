#include "BindTestHarness.h"
#include "Game/HeadlessGameWorld.h"
#include "Bindings/RuntimeScriptClassCoverageUtils.h"
#include "Bindings/RuntimeBoundValueTestInvokers.h"
#include "Bindings/RuntimeTestPropertyPaths.h"
#include "Engine/EngineTypes.h"
#include "GameFramework/Actor.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "UObject/UObjectGlobals.h"
#if WITH_ANGELSCRIPT_TESTS
namespace PhysicsNativeComponentHarnessCoveragePrivate
{
using namespace ScriptClassCoverageUtils;
using namespace ScriptClassCoverageUtils::AngelscriptFunctionalTestUtils;
using namespace AngelscriptTestPropertyPaths;
struct FFunctionInvoker : AngelscriptBoundValueTest::FBoundValueUFunctionInvoker
{
    FAutomationTestBase& Test;bool ArgumentsValid=true;
    FFunctionInvoker(FAutomationTestBase& InTest,UObject* Object,FName Name)
        :FBoundValueUFunctionInvoker(InTest,Object,*Name.ToString()),Test(InTest){}
    bool IsValid() const{return ArgumentsValid&&FBoundValueUFunctionInvoker::IsValid();}
    template<typename T> FFunctionInvoker& AddParam(T Value)
    {
        static_assert(std::is_pointer_v<T> && std::is_base_of_v<UObject,std::remove_pointer_t<T>>);
        if(!ArgumentsValid)return *this;
        FProperty* Property=nullptr;void* Storage=nullptr;
        if(!AddParamSlot(Property,Storage)){ArgumentsValid=false;return *this;}
        auto* ObjectProperty=CastField<FObjectPropertyBase>(Property);
        ArgumentsValid=Test.TestNotNull(TEXT("Actual reflected UObject parameter slot"),ObjectProperty);
        if(!ArgumentsValid)return *this;
        ArgumentsValid=Test.TestTrue(TEXT("Original native object matches reflected parameter class"),!Value||Value->IsA(ObjectProperty->PropertyClass));
        if(ArgumentsValid)ObjectProperty->SetObjectPropertyValue(Storage,Value);
        return *this;
    }
    template<typename T> T CallAndReturn(T Fallback)
    {return ArgumentsValid?FBoundValueUFunctionInvoker::CallAndReturn<T>(Fallback):Fallback;}
};
struct FBindFixture_RuntimePhysicsNativeComponentHarnessCoverageTests_PhysicsNativeComponentHarnessCoverage_0 : ::AngelscriptBindTest::FBindTestFixtureBase
{
	using PhysicsNativeComponentHarnessCoverage = FBindFixture_RuntimePhysicsNativeComponentHarnessCoverageTests_PhysicsNativeComponentHarnessCoverage_0;

	void CharacterMovementPhysicsSettings()
	{
		FCurrentScriptClassRuntime Fixture(*TestRunner);auto* EnginePtr=Fixture.Start();
        ASSERT_THAT(IsNotNull(EnginePtr));if(!EnginePtr)return;
        FAngelscriptEngine& Engine=*EnginePtr;
		FAngelscriptEngineScope Scope(Engine);

		static const FName ModuleName(TEXT("ASCoveragePhysics_CharacterMovement"));
		ON_SCOPE_EXIT
		{
			Engine.DiscardModule(*ModuleName.ToString());
		};

		UClass* ScriptClass = CompileScriptModule(
			*TestRunner,
			Fixture,
			ModuleName,
			TEXT("ASCoveragePhysicsCharacterMovement.as"),
			ScriptClassCoverageUtils::NormalizeInlineASSource(TEXT(R"AS(
			UCLASS()
			class UCoveragePhysicsCharacterMovementHarness : UObject
			{
				UPROPERTY()
				bool MovementModesCovered = false;

				UPROPERTY()
				bool MovementParametersCovered = false;

				UPROPERTY()
				bool MovementQueriesCovered = false;

				UFUNCTION()
				int Run(UCharacterMovementComponent Movement)
				{
					if (Movement == nullptr)
					{
						return 0;
					}

					Movement.SetMovementMode(EMovementMode::MOVE_Walking);
					Movement.MaxWalkSpeed = 700.0f;
					Movement.MaxAcceleration = 2048.0f;
					Movement.BrakingDecelerationWalking = 1024.0f;
					Movement.GroundFriction = 4.0f;
					Movement.JumpZVelocity = 500.0f;
					Movement.AirControl = 0.35f;
					Movement.GravityScale = 1.25f;

					MovementParametersCovered =
						Movement.MaxWalkSpeed > 699.0f
						&& Movement.GetMaxAcceleration() > 2047.0f
						&& Movement.GetMaxBrakingDeceleration() > 1023.0f
						&& Movement.GroundFriction > 3.9f
						&& Movement.JumpZVelocity > 499.0f
						&& Movement.AirControl > 0.34f
						&& Movement.GravityScale > 1.24f;

					bool bWalkingValueReadable = int(EMovementMode::MOVE_Walking) >= 0;
					bool bNavWalkingValueReadable = int(EMovementMode::MOVE_NavWalking) >= 0;
					bool bFallingValueReadable = int(EMovementMode::MOVE_Falling) >= 0;
					bool bSwimmingValueReadable = int(EMovementMode::MOVE_Swimming) >= 0;
					bool bFlyingValueReadable = int(EMovementMode::MOVE_Flying) >= 0;
					bool bCustomValueReadable = int(EMovementMode::MOVE_Custom) >= 0;

					Movement.SetMovementMode(EMovementMode::MOVE_Flying);
					bool bFlyingSet = Movement.MovementMode == EMovementMode::MOVE_Flying;
					Movement.SetMovementMode(EMovementMode::MOVE_Falling);
					bool bFallingSet = Movement.MovementMode == EMovementMode::MOVE_Falling;
					Movement.SetMovementMode(EMovementMode::MOVE_Swimming);
					bool bSwimmingQueryCallable = Movement.IsSwimming() || !Movement.IsSwimming();
					Movement.SetMovementMode(EMovementMode::MOVE_Walking);
					bool bWalkingSet = Movement.MovementMode == EMovementMode::MOVE_Walking;

					MovementModesCovered =
						bWalkingValueReadable
						&& bNavWalkingValueReadable
						&& bFallingValueReadable
						&& bSwimmingValueReadable
						&& bFlyingValueReadable
						&& bCustomValueReadable
						&& bFlyingSet
						&& bFallingSet
						&& bWalkingSet;

					FVector CurrentAcceleration = Movement.GetCurrentAcceleration();
					bool bWalkingQueryCallable = Movement.IsWalking() || !Movement.IsWalking();
					bool bFallingQueryCallable = Movement.IsFalling() || !Movement.IsFalling();
					bool bFlyingQueryCallable = Movement.IsFlying() || !Movement.IsFlying();
					MovementQueriesCovered =
						bWalkingQueryCallable
						&& bFallingQueryCallable
						&& bSwimmingQueryCallable
						&& bFlyingQueryCallable
						&& CurrentAcceleration.SizeSquared() >= 0.0f;

					return MovementModesCovered && MovementParametersCovered && MovementQueriesCovered ? 1 : 0;
				}
			}
			)AS")),
			TEXT("UCoveragePhysicsCharacterMovementHarness"));

		ASSERT_THAT(IsNotNull(ScriptClass, TEXT("Character movement coverage harness should compile")));
		if (ScriptClass == nullptr)
		{
			return;
		}

		FActorTestSpawner Spawner;
		Spawner.InitializeGameSubsystems();
		ACharacter* Character = Spawner.GetWorld().SpawnActor<ACharacter>(ACharacter::StaticClass(), FVector::ZeroVector, FRotator::ZeroRotator);
		ASSERT_THAT(IsNotNull(Character, TEXT("Character movement coverage should spawn a native character")));
		if (Character == nullptr)
		{
			return;
		}
		BeginPlayActor(Engine, *Character);

		UCharacterMovementComponent* MovementComponent = Character->GetCharacterMovement();
		ASSERT_THAT(IsNotNull(MovementComponent, TEXT("Native character should own a character movement component")));
		if (MovementComponent == nullptr)
		{
			return;
		}

		UObject* Harness = NewObject<UObject>(GetTransientPackage(), ScriptClass);
		ASSERT_THAT(IsNotNull(Harness, TEXT("Character movement coverage harness should instantiate")));
		if (Harness == nullptr)
		{
			return;
		}

		FFunctionInvoker Invoker(*TestRunner, Harness, FName(TEXT("Run")));
		ASSERT_THAT(IsTrue(Invoker.IsValid(), TEXT("Character movement coverage Run function should resolve")));
		if (!Invoker.IsValid())
		{
			return;
		}

		const int32 Result = Invoker.AddParam<UCharacterMovementComponent*>(MovementComponent).CallAndReturn<int32>(INDEX_NONE);
		ASSERT_THAT(AreEqual(1, Result, TEXT("AS should set and query a native character movement component")));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Harness, TEXT("MovementModesCovered"), true, TEXT("Character movement modes should be AS-visible"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Harness, TEXT("MovementParametersCovered"), true, TEXT("Character movement parameters should round-trip"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Harness, TEXT("MovementQueriesCovered"), true, TEXT("Character movement query methods should be AS-visible"))));

		UClass* MovementClass = MovementComponent->GetClass();
		ASSERT_THAT(IsNotNull(FindFProperty<FByteProperty>(MovementClass, TEXT("MovementMode")), TEXT("Movement mode should be reflected")));
		ASSERT_THAT(IsNotNull(FindFProperty<FFloatProperty>(MovementClass, TEXT("MaxWalkSpeed")), TEXT("MaxWalkSpeed should be reflected")));
		ASSERT_THAT(IsNotNull(FindFProperty<FFloatProperty>(MovementClass, TEXT("MaxAcceleration")), TEXT("MaxAcceleration should be reflected")));
		ASSERT_THAT(IsNotNull(FindFProperty<FFloatProperty>(MovementClass, TEXT("BrakingDecelerationWalking")), TEXT("BrakingDecelerationWalking should be reflected")));
		ASSERT_THAT(IsNotNull(FindFProperty<FFloatProperty>(MovementClass, TEXT("GravityScale")), TEXT("GravityScale should be reflected")));
	}

	void CharacterMovementModeQueryStates()
	{
		FCurrentScriptClassRuntime Fixture(*TestRunner);auto* EnginePtr=Fixture.Start();
        ASSERT_THAT(IsNotNull(EnginePtr));if(!EnginePtr)return;
        FAngelscriptEngine& Engine=*EnginePtr;
		FAngelscriptEngineScope Scope(Engine);

		static const FName ModuleName(TEXT("ASCoveragePhysics_CharacterMovementModeQueryStates"));
		ON_SCOPE_EXIT
		{
			Engine.DiscardModule(*ModuleName.ToString());
		};

		UClass* ScriptClass = CompileScriptModule(
			*TestRunner,
			Fixture,
			ModuleName,
			TEXT("ASCoveragePhysicsCharacterMovementModeQueryStates.as"),
			ScriptClassCoverageUtils::NormalizeInlineASSource(TEXT(R"AS(
			UCLASS()
			class UCoveragePhysicsCharacterMovementModeQueryHarness : UObject
			{
				UPROPERTY()
				bool WalkingStateMatched = false;

				UPROPERTY()
				bool FallingStateMatched = false;

				UPROPERTY()
				bool SwimmingStateMatched = false;

				UPROPERTY()
				bool FlyingStateMatched = false;

				UPROPERTY()
				bool CustomStateMatched = false;

				UFUNCTION()
				int Run(UCharacterMovementComponent Movement)
				{
					if (Movement == nullptr)
					{
						return 0;
					}

					Movement.SetMovementMode(EMovementMode::MOVE_Walking);
					WalkingStateMatched =
						Movement.MovementMode == EMovementMode::MOVE_Walking;

					Movement.SetMovementMode(EMovementMode::MOVE_Falling);
					FallingStateMatched =
						Movement.MovementMode == EMovementMode::MOVE_Falling;

					Movement.SetMovementMode(EMovementMode::MOVE_Swimming);
					SwimmingStateMatched =
						Movement.MovementMode == EMovementMode::MOVE_Swimming;

					Movement.SetMovementMode(EMovementMode::MOVE_Flying);
					FlyingStateMatched =
						Movement.MovementMode == EMovementMode::MOVE_Flying;

					Movement.SetMovementMode(EMovementMode::MOVE_Custom);
					CustomStateMatched =
						Movement.MovementMode == EMovementMode::MOVE_Custom;

					return WalkingStateMatched
						&& FallingStateMatched
						&& SwimmingStateMatched
						&& FlyingStateMatched
						&& CustomStateMatched ? 1 : 0;
				}
			}
			)AS")),
			TEXT("UCoveragePhysicsCharacterMovementModeQueryHarness"));

		ASSERT_THAT(IsNotNull(ScriptClass, TEXT("Character movement mode query harness should compile")));
		if (ScriptClass == nullptr)
		{
			return;
		}

		FActorTestSpawner Spawner;
		Spawner.InitializeGameSubsystems();
		ACharacter* Character = Spawner.GetWorld().SpawnActor<ACharacter>(ACharacter::StaticClass(), FVector::ZeroVector, FRotator::ZeroRotator);
		ASSERT_THAT(IsNotNull(Character, TEXT("Character movement mode query should spawn a native character")));
		if (Character == nullptr)
		{
			return;
		}
		BeginPlayActor(Engine, *Character);

		UCharacterMovementComponent* Movement = Character->GetCharacterMovement();
		ASSERT_THAT(IsNotNull(Movement, TEXT("Native character should own a character movement component")));
		if (Movement == nullptr)
		{
			return;
		}

		UObject* Harness = NewObject<UObject>(GetTransientPackage(), ScriptClass);
		ASSERT_THAT(IsNotNull(Harness, TEXT("Character movement mode query harness should instantiate")));
		if (Harness == nullptr)
		{
			return;
		}

		FFunctionInvoker Invoker(*TestRunner, Harness, FName(TEXT("Run")));
		ASSERT_THAT(IsTrue(Invoker.IsValid(), TEXT("Character movement mode query Run function should resolve")));
		if (!Invoker.IsValid())
		{
			return;
		}

		const int32 Result = Invoker.AddParam<UCharacterMovementComponent*>(Movement).CallAndReturn<int32>(INDEX_NONE);
		ASSERT_THAT(AreEqual(1, Result, TEXT("AS should set and query UCharacterMovementComponent movement modes through MovementMode")));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Harness, TEXT("WalkingStateMatched"), true, TEXT("MOVE_Walking should round-trip through MovementMode"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Harness, TEXT("FallingStateMatched"), true, TEXT("MOVE_Falling should round-trip through MovementMode"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Harness, TEXT("SwimmingStateMatched"), true, TEXT("MOVE_Swimming should round-trip through MovementMode"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Harness, TEXT("FlyingStateMatched"), true, TEXT("MOVE_Flying should round-trip through MovementMode"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Harness, TEXT("CustomStateMatched"), true, TEXT("MOVE_Custom should round-trip through MovementMode"))));
	}

	void CharacterMovementVelocityQuery()
	{
		FCurrentScriptClassRuntime Fixture(*TestRunner);auto* EnginePtr=Fixture.Start();
        ASSERT_THAT(IsNotNull(EnginePtr));if(!EnginePtr)return;
        FAngelscriptEngine& Engine=*EnginePtr;
		FAngelscriptEngineScope Scope(Engine);

		static const FName ModuleName(TEXT("ASCoveragePhysics_CharacterMovementVelocityQuery"));
		ON_SCOPE_EXIT
		{
			Engine.DiscardModule(*ModuleName.ToString());
		};

		UClass* ScriptClass = CompileScriptModule(
			*TestRunner,
			Fixture,
			ModuleName,
			TEXT("ASCoveragePhysicsCharacterMovementVelocityQuery.as"),
			ScriptClassCoverageUtils::NormalizeInlineASSource(TEXT(R"AS(
			UCLASS()
			class UCoveragePhysicsCharacterMovementVelocityQueryHarness : UObject
			{
				UPROPERTY()
				bool VelocityRoundTripped = false;

				UPROPERTY()
				bool CurrentAccelerationQueried = false;

				UFUNCTION()
				int Run(UCharacterMovementComponent Movement)
				{
					if (Movement == nullptr)
					{
						return 0;
					}

					FVector TargetVelocity = FVector(120.0f, -30.0f, 45.0f);
					Movement.Velocity = TargetVelocity;
					FVector QueriedVelocity = Movement.Velocity;
					VelocityRoundTripped =
						QueriedVelocity.X > 119.99f
						&& QueriedVelocity.X < 120.01f
						&& QueriedVelocity.Y > -30.01f
						&& QueriedVelocity.Y < -29.99f
						&& QueriedVelocity.Z > 44.99f
						&& QueriedVelocity.Z < 45.01f;

					FVector CurrentAcceleration = Movement.GetCurrentAcceleration();
					CurrentAccelerationQueried = CurrentAcceleration.Equals(FVector::ZeroVector, 0.01f);
					return VelocityRoundTripped && CurrentAccelerationQueried ? 1 : 0;
				}
			}
			)AS")),
			TEXT("UCoveragePhysicsCharacterMovementVelocityQueryHarness"));

		ASSERT_THAT(IsNotNull(ScriptClass, TEXT("Character movement velocity query harness should compile")));
		if (ScriptClass == nullptr)
		{
			return;
		}

		FActorTestSpawner Spawner;
		Spawner.InitializeGameSubsystems();
		ACharacter* Character = Spawner.GetWorld().SpawnActor<ACharacter>(ACharacter::StaticClass(), FVector::ZeroVector, FRotator::ZeroRotator);
		ASSERT_THAT(IsNotNull(Character, TEXT("Character movement velocity query should spawn a native character")));
		if (Character == nullptr)
		{
			return;
		}
		BeginPlayActor(Engine, *Character);

		UCharacterMovementComponent* Movement = Character->GetCharacterMovement();
		ASSERT_THAT(IsNotNull(Movement, TEXT("Native character should own a character movement component")));
		if (Movement == nullptr)
		{
			return;
		}

		UObject* Harness = NewObject<UObject>(GetTransientPackage(), ScriptClass);
		ASSERT_THAT(IsNotNull(Harness, TEXT("Character movement velocity query harness should instantiate")));
		if (Harness == nullptr)
		{
			return;
		}

		FFunctionInvoker Invoker(*TestRunner, Harness, FName(TEXT("Run")));
		ASSERT_THAT(IsTrue(Invoker.IsValid(), TEXT("Character movement velocity query Run function should resolve")));
		if (!Invoker.IsValid())
		{
			return;
		}

		const int32 Result = Invoker.AddParam<UCharacterMovementComponent*>(Movement).CallAndReturn<int32>(INDEX_NONE);
		ASSERT_THAT(AreEqual(1, Result, TEXT("AS should query UCharacterMovementComponent velocity and acceleration through a native component parameter")));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Harness, TEXT("VelocityRoundTripped"), true, TEXT("UCharacterMovementComponent Velocity should be script-writable and script-readable"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Harness, TEXT("CurrentAccelerationQueried"), true, TEXT("GetCurrentAcceleration should report deterministic zero acceleration without movement input"))));
	}

	void PhysicsMaterialHitResultReference()
	{
		FCurrentScriptClassRuntime Fixture(*TestRunner);auto* EnginePtr=Fixture.Start();
        ASSERT_THAT(IsNotNull(EnginePtr));if(!EnginePtr)return;
        FAngelscriptEngine& Engine=*EnginePtr;
		FAngelscriptEngineScope Scope(Engine);

		static const FName ModuleName(TEXT("ASCoveragePhysics_PhysicsMaterial"));
		ON_SCOPE_EXIT
		{
			Engine.DiscardModule(*ModuleName.ToString());
		};

		UClass* ScriptClass = CompileScriptModule(
			*TestRunner,
			Fixture,
			ModuleName,
			TEXT("ASCoveragePhysicsMaterial.as"),
			ScriptClassCoverageUtils::NormalizeInlineASSource(TEXT(R"AS(
			UCLASS()
			class UCoveragePhysicsMaterialHarness : UObject
			{
				UPROPERTY()
				bool MaterialFieldsRead = false;

				UPROPERTY()
				bool QueryParamsPhysicalMaterialFlagRoundTripped = false;

				UPROPERTY()
				bool HitResultPhysicalMaterialRoundTripped = false;

				UFUNCTION()
				int Run(UPhysicalMaterial Material)
				{
					if (Material == nullptr)
					{
						return 0;
					}

					MaterialFieldsRead =
						Material.Friction > 0.59f
						&& Material.Restitution > 0.39f
						&& Material.Density > 1.19f;

					FCollisionQueryParams QueryParams;
					QueryParams.bReturnPhysicalMaterial = true;
					QueryParamsPhysicalMaterialFlagRoundTripped = QueryParams.bReturnPhysicalMaterial;

					FHitResult Hit;
					Hit.SetPhysMaterial(Material);
					HitResultPhysicalMaterialRoundTripped = Hit.GetPhysMaterial() == Material;

					return MaterialFieldsRead && QueryParamsPhysicalMaterialFlagRoundTripped && HitResultPhysicalMaterialRoundTripped ? 1 : 0;
				}
			}
			)AS")),
			TEXT("UCoveragePhysicsMaterialHarness"));

		ASSERT_THAT(IsNotNull(ScriptClass, TEXT("Physics material harness should compile")));
		if (ScriptClass == nullptr)
		{
			return;
		}

		UObject* Harness = NewObject<UObject>(GetTransientPackage(), ScriptClass);
		ASSERT_THAT(IsNotNull(Harness, TEXT("Physics material harness should instantiate")));
		if (Harness == nullptr)
		{
			return;
		}

		UClass* PhysicalMaterialClass = StaticLoadClass(UObject::StaticClass(), nullptr, TEXT("/Script/PhysicsCore.PhysicalMaterial"));
		ASSERT_THAT(IsNotNull(PhysicalMaterialClass, TEXT("Physics material class should load through reflection")));
		if (PhysicalMaterialClass == nullptr)
		{
			return;
		}

		UObject* Material = NewObject<UObject>(GetTransientPackage(), PhysicalMaterialClass);
		ASSERT_THAT(IsNotNull(Material, TEXT("Physics material test should create a physical material")));
		if (Material == nullptr)
		{
			return;
		}

		auto SetNumericProperty = [Material](FName PropertyName, double Value) -> bool
		{
			if (FFloatProperty* FloatProperty = FindFProperty<FFloatProperty>(Material->GetClass(), PropertyName))
			{
				FloatProperty->SetPropertyValue_InContainer(Material, static_cast<float>(Value));
				return true;
			}
			if (FDoubleProperty* DoubleProperty = FindFProperty<FDoubleProperty>(Material->GetClass(), PropertyName))
			{
				DoubleProperty->SetPropertyValue_InContainer(Material, Value);
				return true;
			}
			return false;
		};
		ASSERT_THAT(IsTrue(SetNumericProperty(TEXT("Friction"), 0.6), TEXT("Physics material should expose Friction for setup")));
		ASSERT_THAT(IsTrue(SetNumericProperty(TEXT("Restitution"), 0.4), TEXT("Physics material should expose Restitution for setup")));
		ASSERT_THAT(IsTrue(SetNumericProperty(TEXT("Density"), 1.2), TEXT("Physics material should expose Density for setup")));

		FFunctionInvoker Invoker(*TestRunner, Harness, FName(TEXT("Run")));
		ASSERT_THAT(IsTrue(Invoker.IsValid(), TEXT("Physics material harness Run function should resolve")));
		if (!Invoker.IsValid())
		{
			return;
		}
		const int32 Result = Invoker.AddParam<UObject*>(Material).CallAndReturn<int32>(INDEX_NONE);
		ASSERT_THAT(AreEqual(1, Result, TEXT("AS should read physical material fields and request physical material query results")));

		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Harness, TEXT("MaterialFieldsRead"), true, TEXT("Physical material friction, restitution, and density should be AS-readable"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Harness, TEXT("QueryParamsPhysicalMaterialFlagRoundTripped"), true, TEXT("Collision query physical material flag should round-trip"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Harness, TEXT("HitResultPhysicalMaterialRoundTripped"), true, TEXT("HitResult physical material reference should round-trip"))));
	}
};

TEST_CASE("AngelscriptBind.Game.PhysicsNativeComponentHarnessCoverage.CharacterMovementPhysicsSettings", "[Game][PhysicsNativeComponentHarnessCoverage]")
{
	FBindFixture_RuntimePhysicsNativeComponentHarnessCoverageTests_PhysicsNativeComponentHarnessCoverage_0 FixtureInstance;
	FixtureInstance.CharacterMovementPhysicsSettings();
}
TEST_CASE("AngelscriptBind.Game.PhysicsNativeComponentHarnessCoverage.CharacterMovementModeQueryStates", "[Game][PhysicsNativeComponentHarnessCoverage]")
{
	FBindFixture_RuntimePhysicsNativeComponentHarnessCoverageTests_PhysicsNativeComponentHarnessCoverage_0 FixtureInstance;
	FixtureInstance.CharacterMovementModeQueryStates();
}
TEST_CASE("AngelscriptBind.Game.PhysicsNativeComponentHarnessCoverage.CharacterMovementVelocityQuery", "[Game][PhysicsNativeComponentHarnessCoverage]")
{
	FBindFixture_RuntimePhysicsNativeComponentHarnessCoverageTests_PhysicsNativeComponentHarnessCoverage_0 FixtureInstance;
	FixtureInstance.CharacterMovementVelocityQuery();
}
TEST_CASE("AngelscriptBind.Game.PhysicsNativeComponentHarnessCoverage.PhysicsMaterialHitResultReference", "[Game][PhysicsNativeComponentHarnessCoverage]")
{
	FBindFixture_RuntimePhysicsNativeComponentHarnessCoverageTests_PhysicsNativeComponentHarnessCoverage_0 FixtureInstance;
	FixtureInstance.PhysicsMaterialHitResultReference();
}

}
#endif
