#include "BindTestHarness.h"
#include "Game/HeadlessGameWorld.h"
#include "Bindings/RuntimePreprocessorTestUtils.h"
#include "Bindings/RuntimeTestPropertyPaths.h"
#include "GameFramework/Actor.h"
#include "GameFramework/HUD.h"
#include "UObject/Class.h"
#include "UObject/UnrealType.h"

#if WITH_ANGELSCRIPT_TESTS

using namespace AngelscriptPreprocessorTestUtils;
using namespace AngelscriptTestPropertyPaths;

struct FBindFixture_RuntimeUClassActorDispatchCoverageTests_UClassActorDispatchCoverage_0 : ::AngelscriptBindTest::FBindTestFixtureBase
{
	using UClassActorDispatchCoverage = FBindFixture_RuntimeUClassActorDispatchCoverageTests_UClassActorDispatchCoverage_0;

    static bool CompileUClassFixture(FAutomationTestBase& Test, FRuntimeLiteralFixture& Runtime,
        FName OriginalModuleName, const FString& Filename, const FString& ScriptSource)
    {
        FCompileObservation Observation;
        const FName ActualModuleName(*FPaths::GetBaseFilename(Filename));
        const bool bCompiled = Runtime.Compile(ActualModuleName, Filename, ScriptSource, Observation);
        return Test.TestTrue(*FString::Printf(TEXT("UCLASS coverage module '%s' should compile"), *OriginalModuleName.ToString()), bCompiled);
    }

	inline void BeginPlayActor(FAngelscriptEngine& Engine, AActor& Actor)
	{
		FAngelscriptEngineScope ActorScope(Engine, &Actor);

		if (!Actor.HasActorBegunPlay())
		{
			Actor.DispatchBeginPlay();
		}
	}

	template <typename ActorType = AActor>
	inline ActorType* SpawnScriptActor(
		FAutomationTestBase& Test,
		FActorTestSpawner& Spawner,
		UClass* ScriptClass,
		const FActorSpawnParameters& SpawnParameters = FActorSpawnParameters(),
		const FVector& Location = FVector::ZeroVector,
		const FRotator& Rotation = FRotator::ZeroRotator)
	{
		if (!Test.TestNotNull(TEXT("Test actor class should be valid for spawning"), ScriptClass))
		{
			return nullptr;
		}

		return &Spawner.SpawnActorAt<ActorType>(Location, Rotation, SpawnParameters, ScriptClass);
	}

	void UClassAbstractActorSpawnIsRejected()
	{
		FRuntimeLiteralFixture Runtime(*TestRunner);
		static const FName ModuleName(TEXT("ASCoverageUClass_AbstractActorSpawnIsRejected"));

		const FString ScriptSource = TEXT(R"AS(
			UCLASS(Abstract)
			class ACoverageUClassUnspawnableAbstractActor : AActor
			{
				UPROPERTY()
				int AbstractValue = 19;
			}

			UCLASS()
			class ACoverageUClassSpawnableConcreteActor : ACoverageUClassUnspawnableAbstractActor
			{
				UPROPERTY()
				int ConcreteValue = 0;

				ACoverageUClassSpawnableConcreteActor()
				{
					ConcreteValue = 23;
				}
			}
			)AS");

		ASSERT_THAT(IsTrue(CompileUClassFixture(*TestRunner, Runtime, ModuleName, TEXT("ASCoverageUClassAbstractActorSpawnIsRejected.as"), ScriptSource)));
		auto* CompiledEngine = FAngelscriptEngine::TryGetByScriptEngine(Runtime.CompiledOwner->GetScriptEngine());
		ASSERT_THAT(IsNotNull(CompiledEngine));
		if (!CompiledEngine) return;
		FAngelscriptEngine& Engine = *CompiledEngine;
		FAngelscriptEngineScope Scope(Engine);

		UClass* AbstractActorClass = Runtime.CompiledOwner->FindScriptClass(TEXT("ACoverageUClassUnspawnableAbstractActor"));
		UClass* ConcreteActorClass = Runtime.CompiledOwner->FindScriptClass(TEXT("ACoverageUClassSpawnableConcreteActor"));
		ASSERT_THAT(IsNotNull(AbstractActorClass, TEXT("Abstract actor class should be generated")));
		ASSERT_THAT(IsNotNull(ConcreteActorClass, TEXT("Concrete actor class should be generated")));
		if (AbstractActorClass == nullptr || ConcreteActorClass == nullptr)
		{
			return;
		}

		ASSERT_THAT(IsTrue(AbstractActorClass->HasAnyClassFlags(CLASS_Abstract), TEXT("Abstract actor class should carry CLASS_Abstract")));
		ASSERT_THAT(IsFalse(ConcreteActorClass->HasAnyClassFlags(CLASS_Abstract), TEXT("Concrete actor subclass should not carry CLASS_Abstract")));

		FActorTestSpawner Spawner;
		Spawner.InitializeGameSubsystems();

		FActorSpawnParameters SpawnParameters;
		SpawnParameters.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

		TestRunner->AddExpectedError(TEXT("SpawnActor failed because class"), EAutomationExpectedErrorFlags::Contains, 1);
		AActor* AbstractActor = Spawner.GetWorld().SpawnActor<AActor>(AbstractActorClass, FVector::ZeroVector, FRotator::ZeroRotator, SpawnParameters);
		ASSERT_THAT(IsNull(AbstractActor, TEXT("SpawnActor should reject abstract script actor classes")));

		AActor* ConcreteActor = SpawnScriptActor(*TestRunner, Spawner, ConcreteActorClass);
		ASSERT_THAT(IsNotNull(ConcreteActor, TEXT("Concrete subclass of an abstract script actor should spawn")));
		if (ConcreteActor == nullptr)
		{
			return;
		}

		ASSERT_THAT(IsTrue(VerifyByPath<FIntProperty, int32>(*TestRunner, ConcreteActor, TEXT("AbstractValue"), 19, TEXT("Concrete actor should inherit abstract base defaults on spawned instances"))));
	}

	void UClassHUDDrawHUDReflectionDispatchBoundary()
	{
		FRuntimeLiteralFixture Runtime(*TestRunner);
		static const FName ModuleName(TEXT("ASCoverageUClass_HUDDrawHUDReflectionDispatchBoundary"));

		const FString ScriptSource = TEXT(R"AS(
			UCLASS()
			class ACoverageUClassDispatchHUD : AHUD
			{
				UPROPERTY()
				int DrawHUDCount = 0;

				UPROPERTY()
				int DrawHUDMarker = 0;

				UPROPERTY()
				int LastDrawHUDSizeX = 0;

				UPROPERTY()
				int LastDrawHUDSizeY = 0;

				UFUNCTION(BlueprintOverride)
				void DrawHUD(int SizeX, int SizeY)
				{
					DrawHUDCount++;
					DrawHUDMarker = 77;
					LastDrawHUDSizeX = SizeX;
					LastDrawHUDSizeY = SizeY;
				}
			}
			)AS");

		ASSERT_THAT(IsTrue(CompileUClassFixture(*TestRunner, Runtime, ModuleName, TEXT("ASCoverageUClassHUDDrawHUDReflectionDispatchBoundary.as"), ScriptSource)));
		auto* CompiledEngine = FAngelscriptEngine::TryGetByScriptEngine(Runtime.CompiledOwner->GetScriptEngine());
		ASSERT_THAT(IsNotNull(CompiledEngine));
		if (!CompiledEngine) return;
		FAngelscriptEngine& Engine = *CompiledEngine;
		FAngelscriptEngineScope Scope(Engine);

		UClass* HUDClass = Runtime.CompiledOwner->FindScriptClass(TEXT("ACoverageUClassDispatchHUD"));
		ASSERT_THAT(IsNotNull(HUDClass, TEXT("HUD DrawHUD class should be generated")));
		if (HUDClass == nullptr)
		{
			return;
		}

		ASSERT_THAT(IsTrue(HUDClass->IsChildOf(AHUD::StaticClass()), TEXT("HUD DrawHUD class should inherit AHUD")));

		UFunction* DrawHUDFunction = HUDClass->FindFunctionByName(TEXT("ReceiveDrawHUD"));
		ASSERT_THAT(IsNotNull(DrawHUDFunction, TEXT("DrawHUD override should reflect through the ReceiveDrawHUD event boundary")));
		if (DrawHUDFunction == nullptr)
		{
			return;
		}

		ASSERT_THAT(IsTrue(DrawHUDFunction->HasAnyFunctionFlags(FUNC_Event), TEXT("ReceiveDrawHUD should remain an event function")));
		ASSERT_THAT(IsTrue(DrawHUDFunction->HasAnyFunctionFlags(FUNC_BlueprintEvent), TEXT("ReceiveDrawHUD should remain a Blueprint event function")));
		ASSERT_THAT(IsNull(DrawHUDFunction->GetReturnProperty(), TEXT("ReceiveDrawHUD should remain void")));
		FIntProperty* SizeXProperty = FindFProperty<FIntProperty>(DrawHUDFunction, TEXT("SizeX"));
		FIntProperty* SizeYProperty = FindFProperty<FIntProperty>(DrawHUDFunction, TEXT("SizeY"));
		ASSERT_THAT(IsNotNull(SizeXProperty, TEXT("ReceiveDrawHUD should expose SizeX as an int parameter")));
		ASSERT_THAT(IsNotNull(SizeYProperty, TEXT("ReceiveDrawHUD should expose SizeY as an int parameter")));
		if (SizeXProperty == nullptr || SizeYProperty == nullptr)
		{
			return;
		}

		FActorTestSpawner Spawner;
		Spawner.InitializeGameSubsystems();
		AActor* Actor = SpawnScriptActor(*TestRunner, Spawner, HUDClass);
		AHUD* HUD = Cast<AHUD>(Actor);
		ASSERT_THAT(IsNotNull(HUD, TEXT("Generated HUD should spawn as AHUD")));
		if (HUD == nullptr)
		{
			return;
		}

		{
			FAngelscriptEngineScope HUDScope(Engine, HUD);
			HUD->ReceiveDrawHUD(640, 360);
		}

		ASSERT_THAT(IsTrue(VerifyByPath<FIntProperty, int32>(*TestRunner, HUD, TEXT("DrawHUDCount"), 1, TEXT("ReceiveDrawHUD should dispatch to the AS DrawHUD override once"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FIntProperty, int32>(*TestRunner, HUD, TEXT("DrawHUDMarker"), 77, TEXT("AS DrawHUD override should update HUD state through reflected dispatch"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FIntProperty, int32>(*TestRunner, HUD, TEXT("LastDrawHUDSizeX"), 640, TEXT("ReceiveDrawHUD should pass SizeX through the AS DrawHUD boundary"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FIntProperty, int32>(*TestRunner, HUD, TEXT("LastDrawHUDSizeY"), 360, TEXT("ReceiveDrawHUD should pass SizeY through the AS DrawHUD boundary"))));
	}

	void UClassAbstractInheritanceAndCastingRuntime()
	{
		FRuntimeLiteralFixture Runtime(*TestRunner);
		static const FName ModuleName(TEXT("ASCoverageUClass_AbstractInheritanceCastingRuntime"));

		const FString ScriptSource = TEXT(R"AS(
			UCLASS(Abstract, Blueprintable)
			class ACoverageUClassRuntimeAbstractBase : AActor
			{
				UPROPERTY()
				int CallChain = 0;

				void ApplyStep()
				{
					CallChain = CallChain * 10 + 1;
				}
			}

			UCLASS()
			class ACoverageUClassRuntimeMid : ACoverageUClassRuntimeAbstractBase
			{
				void ApplyStep()
				{
					Super::ApplyStep();
					CallChain = CallChain * 10 + 2;
				}
			}

			UCLASS()
			class ACoverageUClassRuntimeLeaf : ACoverageUClassRuntimeMid
			{
				UPROPERTY()
				int UpcastWorked = 0;

				UPROPERTY()
				int DowncastWorked = 0;

				UPROPERTY()
				int InvalidCastFailed = 0;

				void ApplyStep()
				{
					Super::ApplyStep();
					CallChain = CallChain * 10 + 3;
				}

				UFUNCTION(BlueprintOverride)
				void BeginPlay()
				{
					ApplyStep();

					ACoverageUClassRuntimeAbstractBase BaseRef = this;
					if (BaseRef != nullptr && BaseRef.CallChain == 123)
					{
						UpcastWorked = 1;
					}

					ACoverageUClassRuntimeLeaf LeafRef = Cast<ACoverageUClassRuntimeLeaf>(BaseRef);
					if (LeafRef != nullptr)
					{
						DowncastWorked = 1;
					}

					ACoverageUClassRuntimeMid SpawnedMid = Cast<ACoverageUClassRuntimeMid>(SpawnActor(ACoverageUClassRuntimeMid::StaticClass()));
					ACoverageUClassRuntimeLeaf InvalidLeaf = Cast<ACoverageUClassRuntimeLeaf>(SpawnedMid);
					if (SpawnedMid != nullptr && InvalidLeaf == nullptr)
					{
						InvalidCastFailed = 1;
					}
				}
			}
			)AS");

		ASSERT_THAT(IsTrue(CompileUClassFixture(*TestRunner, Runtime, ModuleName, TEXT("ASCoverageUClassAbstractInheritanceCastingRuntime.as"), ScriptSource)));
		auto* CompiledEngine = FAngelscriptEngine::TryGetByScriptEngine(Runtime.CompiledOwner->GetScriptEngine());
		ASSERT_THAT(IsNotNull(CompiledEngine));
		if (!CompiledEngine) return;
		FAngelscriptEngine& Engine = *CompiledEngine;
		FAngelscriptEngineScope Scope(Engine);

		UClass* AbstractBaseClass = Runtime.CompiledOwner->FindScriptClass(TEXT("ACoverageUClassRuntimeAbstractBase"));
		UClass* MidClass = Runtime.CompiledOwner->FindScriptClass(TEXT("ACoverageUClassRuntimeMid"));
		UClass* LeafClass = Runtime.CompiledOwner->FindScriptClass(TEXT("ACoverageUClassRuntimeLeaf"));
		ASSERT_THAT(IsNotNull(AbstractBaseClass, TEXT("Runtime abstract base class should be generated")));
		ASSERT_THAT(IsNotNull(MidClass, TEXT("Runtime mid class should be generated")));
		ASSERT_THAT(IsNotNull(LeafClass, TEXT("Runtime leaf class should be generated")));
		if (AbstractBaseClass == nullptr || MidClass == nullptr || LeafClass == nullptr)
		{
			return;
		}

		ASSERT_THAT(IsTrue(AbstractBaseClass->HasAnyClassFlags(CLASS_Abstract), TEXT("Abstract runtime base should carry CLASS_Abstract")));
		ASSERT_THAT(IsFalse(MidClass->HasAnyClassFlags(CLASS_Abstract), TEXT("Concrete runtime mid class should be spawnable")));
		ASSERT_THAT(IsFalse(LeafClass->HasAnyClassFlags(CLASS_Abstract), TEXT("Concrete runtime leaf class should be spawnable")));
		ASSERT_THAT(IsTrue(MidClass->IsChildOf(AbstractBaseClass), TEXT("Mid class should inherit the abstract base")));
		ASSERT_THAT(IsTrue(LeafClass->IsChildOf(MidClass), TEXT("Leaf class should inherit the mid class")));

		FActorTestSpawner Spawner;
		Spawner.InitializeGameSubsystems();
		AActor* Actor = SpawnScriptActor(*TestRunner, Spawner, LeafClass);
		ASSERT_THAT(IsNotNull(Actor, TEXT("Runtime leaf actor should spawn")));
		if (Actor == nullptr)
		{
			return;
		}

		BeginPlayActor(Engine, *Actor);
		ASSERT_THAT(IsTrue(VerifyByPath<FIntProperty, int32>(*TestRunner, Actor, TEXT("CallChain"), 123, TEXT("Super:: method chain should execute base, mid, and leaf methods"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FIntProperty, int32>(*TestRunner, Actor, TEXT("UpcastWorked"), 1, TEXT("Implicit upcast to abstract base should preserve state"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FIntProperty, int32>(*TestRunner, Actor, TEXT("DowncastWorked"), 1, TEXT("Cast from base reference back to leaf should succeed"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FIntProperty, int32>(*TestRunner, Actor, TEXT("InvalidCastFailed"), 1, TEXT("Cast from mid instance to unrelated leaf instance should fail"))));
	}
};

TEST_CASE("AngelscriptBind.Game.UClassActorDispatchCoverage.UClassAbstractActorSpawnIsRejected", "[Game][UClassActorDispatchCoverage]")
{
	FBindFixture_RuntimeUClassActorDispatchCoverageTests_UClassActorDispatchCoverage_0 FixtureInstance;
	FixtureInstance.UClassAbstractActorSpawnIsRejected();
}
TEST_CASE("AngelscriptBind.Game.UClassActorDispatchCoverage.UClassHUDDrawHUDReflectionDispatchBoundary", "[Game][UClassActorDispatchCoverage]")
{
	FBindFixture_RuntimeUClassActorDispatchCoverageTests_UClassActorDispatchCoverage_0 FixtureInstance;
	FixtureInstance.UClassHUDDrawHUDReflectionDispatchBoundary();
}
TEST_CASE("AngelscriptBind.Game.UClassActorDispatchCoverage.UClassAbstractInheritanceAndCastingRuntime", "[Game][UClassActorDispatchCoverage]")
{
	FBindFixture_RuntimeUClassActorDispatchCoverageTests_UClassActorDispatchCoverage_0 FixtureInstance;
	FixtureInstance.UClassAbstractInheritanceAndCastingRuntime();
}


#endif
