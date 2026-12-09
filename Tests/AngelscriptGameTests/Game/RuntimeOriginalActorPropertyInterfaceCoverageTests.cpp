// Migrated from Legacy/Functional/Actor/AngelscriptActorPropertyInterfaceTests.cpp (all 7 methods).
#include "BindTestHarness.h"
#include "Game/HeadlessGameWorld.h"
#include "Bindings/RuntimeScriptClassCoverageUtils.h"
#include "Bindings/RuntimeBoundValueTestInvokers.h"
#include "Bindings/RuntimeTestPropertyPaths.h"
#include "Components/SceneComponent.h"
#include "GameFramework/Controller.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"

#if WITH_ANGELSCRIPT_TESTS
namespace OriginalActorPropertyInterfaceCoveragePrivate
{
using namespace ScriptClassCoverageUtils;
using namespace ScriptClassCoverageUtils::AngelscriptFunctionalTestUtils;
using namespace AngelscriptTestPropertyPaths;
using namespace AngelscriptPreprocessorTestUtils;

struct FFunctionInvoker : AngelscriptBoundValueTest::FBoundValueUFunctionInvoker
{
	FAutomationTestBase& Test;
	bool ArgumentsValid = true;
	FFunctionInvoker(FAutomationTestBase& InTest, UObject* Object, FName Name)
		: FBoundValueUFunctionInvoker(InTest, Object, *Name.ToString(), Object->FindFunction(Name)), Test(InTest) {}
	bool IsValid() const { return ArgumentsValid && FBoundValueUFunctionInvoker::IsValid(); }
	template <typename T>
	FFunctionInvoker& AddParam(const T& Value)
	{
		if (!ArgumentsValid) return *this;
		if constexpr (std::is_pointer_v<T> && std::is_base_of_v<UObject, std::remove_pointer_t<T>>)
		{
			FProperty* Property = nullptr;
			void* Storage = nullptr;
			if (!AddParamSlot(Property, Storage)) { ArgumentsValid = false; return *this; }
			auto* ObjectProperty = CastField<FObjectPropertyBase>(Property);
			ArgumentsValid = Test.TestNotNull(TEXT("Actual UObject reflection argument"), ObjectProperty);
			if (!ArgumentsValid) return *this;
			ArgumentsValid = Test.TestTrue(TEXT("Object argument matches reflected class"), !Value || Value->IsA(ObjectProperty->PropertyClass));
			if (ArgumentsValid) ObjectProperty->SetObjectPropertyValue(Storage, Value);
		}
		else
		{
			FBoundValueUFunctionInvoker::AddParam<T>(Value);
		}
		return *this;
	}
	bool Call() { return ArgumentsValid && FBoundValueUFunctionInvoker::Call(); }
	template <typename T>
	T CallAndReturn(T Fallback) { return ArgumentsValid ? FBoundValueUFunctionInvoker::CallAndReturn<T>(Fallback) : Fallback; }
};

int32 CallScriptIntFunction(FAutomationTestBase& Test, AActor* Actor, FName FunctionName)
{
	FFunctionInvoker Invoker(Test, Actor, FunctionName);
	if (!Invoker.IsValid()) return INDEX_NONE;
	return Invoker.CallAndReturn<int32>(INDEX_NONE);
}

int32 CallScriptIntFunctionWithPlayerController(
	FAutomationTestBase& Test, AActor* Actor, FName FunctionName, APlayerController* Controller)
{
	FFunctionInvoker Invoker(Test, Actor, FunctionName);
	if (!Invoker.IsValid()) return INDEX_NONE;
	Invoker.AddParam<APlayerController*>(Controller);
	return Invoker.CallAndReturn<int32>(INDEX_NONE);
}

int32 CallScriptIntFunctionWithInstigator(
	FAutomationTestBase& Test, AActor* Actor, FName FunctionName,
	APawn* InstigatorPawn, AController* InstigatorController)
{
	FFunctionInvoker Invoker(Test, Actor, FunctionName);
	if (!Invoker.IsValid()) return INDEX_NONE;
	Invoker.AddParam<APawn*>(InstigatorPawn);
	Invoker.AddParam<AController*>(InstigatorController);
	return Invoker.CallAndReturn<int32>(INDEX_NONE);
}

struct FActorPropertyInterfaceFixture : ::AngelscriptBindTest::FBindTestFixtureBase
{
	void UProperty()
	{
		FCurrentScriptClassRuntime Fixture(*TestRunner);
		auto* EnginePtr = Fixture.Start();
		ASSERT_THAT(IsNotNull(EnginePtr));
		if (!EnginePtr) return;
		FAngelscriptEngine& Engine = *EnginePtr;
		FAngelscriptEngineScope Scope(Engine);

		static const FName ModuleName(TEXT("TestActorUProperty"));
		UClass* ScriptClass = CompileScriptModule(*TestRunner, Fixture, ModuleName,
			TEXT("TestActorUProperty.as"),
			TEXT(R"AS(
UCLASS()
class ATestActorUProperty : AActor
{
	UPROPERTY()
	int Health = 100;

	UPROPERTY()
	FString DisplayName = "TestActor";
}
)AS"),
			TEXT("ATestActorUProperty"));
		if (ScriptClass == nullptr) return;

		FActorTestSpawner Spawner;
		Spawner.InitializeGameSubsystems();
		AActor* Actor = SpawnScriptActor(*TestRunner, Spawner, ScriptClass);
		ASSERT_THAT(IsNotNull(Actor, TEXT("Actor should spawn")));
		if (!Actor) return;
		BeginPlayActor(Engine, *Actor);

		ASSERT_THAT(IsTrue(VerifyByPath<FIntProperty, int32>(*TestRunner, Actor, TEXT("Health"), 100,
			TEXT("Script-defined int UPROPERTY should keep its default value after spawn"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FStrProperty, FString>(*TestRunner, Actor, TEXT("DisplayName"), FString(TEXT("TestActor")),
			TEXT("Script-defined FString UPROPERTY should keep its default value after spawn"))));
	}

	void UFunction()
	{
		FCurrentScriptClassRuntime Fixture(*TestRunner);
		auto* EnginePtr = Fixture.Start();
		ASSERT_THAT(IsNotNull(EnginePtr));
		if (!EnginePtr) return;
		FAngelscriptEngine& Engine = *EnginePtr;
		FAngelscriptEngineScope Scope(Engine);

		static const FName ModuleName(TEXT("TestActorUFunction"));
		UClass* ScriptClass = CompileScriptModule(*TestRunner, Fixture, ModuleName,
			TEXT("TestActorUFunction.as"),
			TEXT(R"AS(
UCLASS()
class ATestActorUFunction : AActor
{
	UPROPERTY()
	int Health = 100;

	UFUNCTION()
	int GetHealth()
	{
		return Health;
	}
}
)AS"),
			TEXT("ATestActorUFunction"));
		if (ScriptClass == nullptr) return;

		FActorTestSpawner Spawner;
		Spawner.InitializeGameSubsystems();
		AActor* Actor = SpawnScriptActor(*TestRunner, Spawner, ScriptClass);
		ASSERT_THAT(IsNotNull(Actor, TEXT("Actor should spawn")));
		if (!Actor) return;
		BeginPlayActor(Engine, *Actor);

		FFunctionInvoker Invoker(*TestRunner, Actor, FName(TEXT("GetHealth")));
		ASSERT_THAT(IsTrue(Invoker.IsValid()));
		if (!Invoker.IsValid()) return;
		const int32 Result = Invoker.CallAndReturn<int32>(INDEX_NONE);
		ASSERT_THAT(AreEqual(100, Result, TEXT("Script-defined UFUNCTION should return the scripted property value")));
	}

	void DefaultValues()
	{
		FCurrentScriptClassRuntime Fixture(*TestRunner);
		auto* EnginePtr = Fixture.Start();
		ASSERT_THAT(IsNotNull(EnginePtr));
		if (!EnginePtr) return;
		FAngelscriptEngine& Engine = *EnginePtr;
		FAngelscriptEngineScope Scope(Engine);

		static const FName ModuleName(TEXT("TestActorDefaultValues"));
		UClass* ScriptClass = CompileScriptModule(*TestRunner, Fixture, ModuleName,
			TEXT("TestActorDefaultValues.as"),
			TEXT(R"AS(
UCLASS()
class ATestActorDefaultValues : AActor
{
	ATestActorDefaultValues()
	{
		PrimaryActorTick.TickInterval = 0.5f;
	}
}
)AS"),
			TEXT("ATestActorDefaultValues"));
		if (ScriptClass == nullptr) return;

		FActorTestSpawner Spawner;
		Spawner.InitializeGameSubsystems();
		AActor* Actor = SpawnScriptActor(*TestRunner, Spawner, ScriptClass);
		ASSERT_THAT(IsNotNull(Actor, TEXT("Actor should spawn")));
		if (!Actor) return;
		BeginPlayActor(Engine, *Actor);

		ASSERT_THAT(IsNear(
			0.5f,
			Actor->PrimaryActorTick.TickInterval,
			KINDA_SMALL_NUMBER,
			TEXT("Script default values should apply the configured tick interval")));
	}

	void InterfaceBoundMethods()
	{
		FCurrentScriptClassRuntime Fixture(*TestRunner);
		auto* EnginePtr = Fixture.Start();
		ASSERT_THAT(IsNotNull(EnginePtr));
		if (!EnginePtr) return;
		FAngelscriptEngine& Engine = *EnginePtr;
		FAngelscriptEngineScope Scope(Engine);

		static const FName ModuleName(TEXT("TestActorInterfaceBoundMethods"));
		UClass* ScriptClass = CompileScriptModule(*TestRunner, Fixture, ModuleName,
			TEXT("TestActorInterfaceBoundMethods.as"),
			TEXT(R"AS(
UCLASS()
class ATestActorInterfaceBoundMethods : AActor
{
	UPROPERTY(DefaultComponent, RootComponent)
	USceneComponent RootScene;

	UFUNCTION()
	int CheckBeforeBeginPlay()
	{
		if (!IsActorInitialized())
			return 10;
		if (HasActorBegunPlay())
			return 20;
		if (!IsHidden())
			return 30;
		if (!GetActorLocation().Equals(FVector(10.0, 20.0, 30.0)))
			return 40;
		if (!GetActorRotation().Equals(FRotator(5.0, 45.0, 15.0), 0.01))
			return 50;

		SetActorScale3D(FVector(2.0, 3.0, 4.0));
		SetActorTickInterval(0.25f);

		if (GetActorNameOrLabel().Len() <= 0)
			return 60;
		if (!IsValid(GetGameInstance()))
			return 70;

		return 1;
	}

	UFUNCTION()
	int CheckInstigator(APawn ExpectedPawn, AController ExpectedController)
	{
		if (GetInstigator() != ExpectedPawn)
			return 100;
		if (GetInstigatorController() != ExpectedController)
			return 110;

		return 1;
	}

	UFUNCTION()
	int CheckAfterBeginPlay()
	{
		if (!HasActorBegunPlay())
			return 80;
		if (!GetActorLocation().Equals(FVector(10.0, 20.0, 30.0)))
			return 90;

		return 1;
	}
}
)AS"),
			TEXT("ATestActorInterfaceBoundMethods"));
		if (ScriptClass == nullptr) return;

		FActorTestSpawner Spawner;
		Spawner.InitializeGameSubsystems();
		AActor* Actor = SpawnScriptActor(*TestRunner, Spawner, ScriptClass, FActorSpawnParameters(),
			FVector(10.0, 20.0, 30.0), FRotator(5.0, 45.0, 15.0));
		ASSERT_THAT(IsNotNull(Actor, TEXT("Actor should spawn")));
		if (!Actor) return;

		Actor->SetActorHiddenInGame(true);

		ASSERT_THAT(AreEqual(
			1,
			CallScriptIntFunction(*TestRunner, Actor, TEXT("CheckBeforeBeginPlay")),
			TEXT("AActor bound methods should report expected pre-BeginPlay state")));
		ASSERT_THAT(IsTrue(
			Actor->GetActorScale3D().Equals(FVector(2.0, 3.0, 4.0)),
			TEXT("SetActorScale3D binding should update native actor scale")));
		ASSERT_THAT(IsNear(
			0.25f,
			Actor->PrimaryActorTick.TickInterval,
			KINDA_SMALL_NUMBER,
			TEXT("SetActorTickInterval binding should update native tick interval")));

		APawn& InstigatorPawn = Spawner.SpawnActor<APawn>();
		APlayerController& InstigatorController = Spawner.SpawnActor<APlayerController>();
		InstigatorController.Possess(&InstigatorPawn);
		Actor->SetInstigator(&InstigatorPawn);

		ASSERT_THAT(AreEqual(
			1,
			CallScriptIntFunctionWithInstigator(*TestRunner, Actor, TEXT("CheckInstigator"), &InstigatorPawn, &InstigatorController),
			TEXT("AActor instigator bindings should return native instigator references")));

		BeginPlayActor(Engine, *Actor);
		ASSERT_THAT(AreEqual(
			1,
			CallScriptIntFunction(*TestRunner, Actor, TEXT("CheckAfterBeginPlay")),
			TEXT("AActor bound methods should report expected post-BeginPlay state")));
	}

	void OldInstigatorAliasNamesAreRejected()
	{
		FRuntimeLiteralFixture Runtime(*TestRunner);

		const FString PawnAliasSource = NormalizeInlineASSource(TEXT(R"AS(
			UCLASS()
			class ATestActorOldInstigatorPawnAliasRejected : AActor
			{
				UFUNCTION()
				bool CheckOldPawnAlias()
				{
					return GetActorInstigator() == nullptr;
				}
			}
			)AS"));

		FCompileObservation PawnObservation;
		const bool bPawnAliasCompiled = Runtime.Compile(
			TEXT("TestActorOldInstigatorPawnAliasRejected"),
			TEXT("TestActorOldInstigatorPawnAliasRejected.as"),
			PawnAliasSource,
			PawnObservation);
		ASSERT_THAT(IsFalse(bPawnAliasCompiled, TEXT("old APawn instigator alias name should no longer compile")));
		ASSERT_THAT(AreEqual(ECompileResult::Error, PawnObservation.CompileResult,
			TEXT("old APawn instigator alias name should surface compile errors")));
		const bool bPawnHasDiag = PawnObservation.Diagnostics.ContainsByPredicate([](const FCompileDiagnosticObservation& D)
		{
			return D.bIsError && D.Message.Contains(TEXT("GetActorInstigator"));
		});
		ASSERT_THAT(IsTrue(bPawnHasDiag, TEXT("old APawn instigator alias should report a missing signature diagnostic")));
		Runtime.StopCompiled();

		const FString ControllerAliasSource = NormalizeInlineASSource(TEXT(R"AS(
			UCLASS()
			class ATestActorOldInstigatorControllerAliasRejected : AActor
			{
				UFUNCTION()
				bool CheckOldControllerAlias()
				{
					return GetActorInstigatorController() == nullptr;
				}
			}
			)AS"));

		FCompileObservation ControllerObservation;
		const bool bControllerAliasCompiled = Runtime.Compile(
			TEXT("TestActorOldInstigatorControllerAliasRejected"),
			TEXT("TestActorOldInstigatorControllerAliasRejected.as"),
			ControllerAliasSource,
			ControllerObservation);
		ASSERT_THAT(IsFalse(bControllerAliasCompiled, TEXT("old controller instigator alias name should no longer compile")));
		ASSERT_THAT(AreEqual(ECompileResult::Error, ControllerObservation.CompileResult,
			TEXT("old controller instigator alias name should surface compile errors")));
		const bool bControllerHasDiag = ControllerObservation.Diagnostics.ContainsByPredicate([](const FCompileDiagnosticObservation& D)
		{
			return D.bIsError && D.Message.Contains(TEXT("GetActorInstigatorController"));
		});
		ASSERT_THAT(IsTrue(bControllerHasDiag, TEXT("old controller instigator alias should report a missing signature diagnostic")));
		Runtime.StopCompiled();
	}

	void InterfaceComponentAndInput()
	{
		FCurrentScriptClassRuntime Fixture(*TestRunner);
		auto* EnginePtr = Fixture.Start();
		ASSERT_THAT(IsNotNull(EnginePtr));
		if (!EnginePtr) return;
		FAngelscriptEngine& Engine = *EnginePtr;
		FAngelscriptEngineScope Scope(Engine);

		static const FName ModuleName(TEXT("TestActorInterfaceComponentAndInput"));
		UClass* ScriptClass = CompileScriptModule(*TestRunner, Fixture, ModuleName,
			TEXT("TestActorInterfaceComponentAndInput.as"),
			TEXT(R"AS(
UCLASS()
class UTestActorInterfaceRootComponent : USceneComponent
{
}

UCLASS()
class UTestActorInterfaceExtraComponent : USceneComponent
{
}

UCLASS()
class ATestActorInterfaceComponentAndInput : AActor
{
	UPROPERTY(DefaultComponent, RootComponent)
	UTestActorInterfaceRootComponent RootScene;

	UPROPERTY(DefaultComponent, Attach = RootScene)
	UTestActorInterfaceExtraComponent ExtraScene;

	UFUNCTION()
	int CheckComponentsAndInput(APlayerController Controller)
	{
		TArray<USceneComponent> SceneComponents;
		GetComponentsByClass(SceneComponents);
		if (SceneComponents.Num() != 2)
			return 10;

		TArray<UTestActorInterfaceExtraComponent> ExtraComponents;
		GetComponentsByClass(UTestActorInterfaceExtraComponent::StaticClass(), ExtraComponents);
		if (ExtraComponents.Num() != 1)
			return 20;

		TArray<UActorComponent> ActorComponents;
		GetComponentsByClass(USceneComponent::StaticClass(), ActorComponents);
		if (ActorComponents.Num() != 2)
			return 30;

		if (GetInputComponent() != nullptr)
			return 40;
		EnableInput(Controller);
		if (GetInputComponent() == nullptr)
			return 50;
		DisableInput(Controller);

		return 1;
	}
}
)AS"),
			TEXT("ATestActorInterfaceComponentAndInput"));
		if (ScriptClass == nullptr) return;

		FActorTestSpawner Spawner;
		Spawner.InitializeGameSubsystems();
		AActor* Actor = SpawnScriptActor(*TestRunner, Spawner, ScriptClass);
		ASSERT_THAT(IsNotNull(Actor, TEXT("Actor should spawn")));
		if (!Actor) return;

		APlayerController& PlayerController = Spawner.SpawnActor<APlayerController>();
		ASSERT_THAT(AreEqual(
			1,
			CallScriptIntFunctionWithPlayerController(*TestRunner, Actor, TEXT("CheckComponentsAndInput"), &PlayerController),
			TEXT("AActor component and input bindings should operate from script")));
	}

	void InterfaceSpawnAndQuery()
	{
		FCurrentScriptClassRuntime Fixture(*TestRunner);
		auto* EnginePtr = Fixture.Start();
		ASSERT_THAT(IsNotNull(EnginePtr));
		if (!EnginePtr) return;
		FAngelscriptEngine& Engine = *EnginePtr;
		FAngelscriptEngineScope Scope(Engine);

		static const FName ModuleName(TEXT("TestActorInterfaceSpawnAndQuery"));
		UClass* ScriptClass = CompileScriptModule(*TestRunner, Fixture, ModuleName,
			TEXT("TestActorInterfaceSpawnAndQuery.as"),
			TEXT(R"AS(
UCLASS()
class ATestActorInterfaceSpawned : AActor
{
	ATestActorInterfaceSpawned()
	{
		Tags.Add(FName("ActorInterfaceSpawned"));
	}

	UPROPERTY(DefaultComponent, RootComponent)
	USceneComponent RootScene;

	UPROPERTY()
	int Marker = 7;
}

UCLASS()
class ATestActorInterfaceSpawnAndQuery : AActor
{
	UFUNCTION()
	int RunSpawnAndQuery()
	{
		AActor NativeSpawned = AActor::Spawn(FVector(100.0, 0.0, 0.0), FRotator::ZeroRotator, FName("ActorInterfaceNativeSpawned"));
		if (!IsValid(NativeSpawned))
			return 10;

		AActor GenericSpawned = SpawnActor(ATestActorInterfaceSpawned::StaticClass(), FVector(200.0, 0.0, 0.0), FRotator::ZeroRotator, FName("ActorInterfaceGenericSpawned"));
		if (!IsValid(GenericSpawned))
			return 20;

		AActor DeferredSpawned = SpawnActor(ATestActorInterfaceSpawned::StaticClass(), FVector(300.0, 0.0, 0.0), FRotator::ZeroRotator, FName("ActorInterfaceDeferredSpawned"), true);
		if (!IsValid(DeferredSpawned))
			return 30;
		FinishSpawningActor(DeferredSpawned);
		if (!DeferredSpawned.GetActorLocation().Equals(FVector(300.0, 0.0, 0.0)))
			return 40;

		AActor DeferredTransformSpawned = SpawnActor(ATestActorInterfaceSpawned::StaticClass(), FVector::ZeroVector, FRotator::ZeroRotator, FName("ActorInterfaceDeferredTransformSpawned"), true);
		if (!IsValid(DeferredTransformSpawned))
			return 45;
		FinishSpawningActor(DeferredTransformSpawned, FTransform(FRotator::ZeroRotator, FVector(350.0, 0.0, 0.0), FVector::OneVector));
		if (!DeferredTransformSpawned.GetActorLocation().Equals(FVector(350.0, 0.0, 0.0)))
			return 46;

		AActor PersistentSpawned = SpawnPersistentActor(ATestActorInterfaceSpawned::StaticClass(), FVector(400.0, 0.0, 0.0), FRotator::ZeroRotator, FName("ActorInterfacePersistentSpawned"));
		if (!IsValid(PersistentSpawned))
			return 50;

		AActor PersistentDeferredSpawned = SpawnPersistentActor(ATestActorInterfaceSpawned::StaticClass(), FVector(450.0, 0.0, 0.0), FRotator::ZeroRotator, FName("ActorInterfacePersistentDeferredSpawned"), true);
		if (!IsValid(PersistentDeferredSpawned))
			return 55;
		FinishSpawningActor(PersistentDeferredSpawned);
		if (!PersistentDeferredSpawned.GetActorLocation().Equals(FVector(450.0, 0.0, 0.0)))
			return 56;

		TArray<ATestActorInterfaceSpawned> TypedActors;
		GetAllActorsOfClass(TypedActors);
		if (TypedActors.Num() < 5)
			return 60;

		TArray<AActor> ExplicitClassActors;
		GetAllActorsOfClass(ATestActorInterfaceSpawned::StaticClass(), ExplicitClassActors);
		if (ExplicitClassActors.Num() < 5)
			return 70;

		TArray<AActor> TaggedActors;
		GetAllActorsOfClassWithTag(FName("ActorInterfaceSpawned"), TaggedActors);
		if (TaggedActors.Num() < 5)
			return 80;

		return 1;
	}
}
)AS"),
			TEXT("ATestActorInterfaceSpawnAndQuery"));
		if (ScriptClass == nullptr) return;

		FActorTestSpawner Spawner;
		Spawner.InitializeGameSubsystems();
		AActor* Actor = SpawnScriptActor(*TestRunner, Spawner, ScriptClass);
		ASSERT_THAT(IsNotNull(Actor, TEXT("Actor should spawn")));
		if (!Actor) return;

		BeginPlayActor(Engine, *Actor);
		ASSERT_THAT(AreEqual(
			1,
			CallScriptIntFunction(*TestRunner, Actor, TEXT("RunSpawnAndQuery")),
			TEXT("AActor spawn and world query bindings should operate from script")));
	}
};
}

TEST_CASE("AngelscriptGame.Game.ActorPropertyInterface.UProperty", "[Game][ActorPropertyInterface]")
{
	OriginalActorPropertyInterfaceCoveragePrivate::FActorPropertyInterfaceFixture Fixture;
	Fixture.UProperty();
}
TEST_CASE("AngelscriptGame.Game.ActorPropertyInterface.UFunction", "[Game][ActorPropertyInterface]")
{
	OriginalActorPropertyInterfaceCoveragePrivate::FActorPropertyInterfaceFixture Fixture;
	Fixture.UFunction();
}
TEST_CASE("AngelscriptGame.Game.ActorPropertyInterface.DefaultValues", "[Game][ActorPropertyInterface]")
{
	OriginalActorPropertyInterfaceCoveragePrivate::FActorPropertyInterfaceFixture Fixture;
	Fixture.DefaultValues();
}
TEST_CASE("AngelscriptGame.Game.ActorPropertyInterface.InterfaceBoundMethods", "[Game][ActorPropertyInterface]")
{
	OriginalActorPropertyInterfaceCoveragePrivate::FActorPropertyInterfaceFixture Fixture;
	Fixture.InterfaceBoundMethods();
}
TEST_CASE("AngelscriptGame.Game.ActorPropertyInterface.OldInstigatorAliasNamesAreRejected", "[Game][ActorPropertyInterface]")
{
	OriginalActorPropertyInterfaceCoveragePrivate::FActorPropertyInterfaceFixture Fixture;
	Fixture.OldInstigatorAliasNamesAreRejected();
}
TEST_CASE("AngelscriptGame.Game.ActorPropertyInterface.InterfaceComponentAndInput", "[Game][ActorPropertyInterface]")
{
	OriginalActorPropertyInterfaceCoveragePrivate::FActorPropertyInterfaceFixture Fixture;
	Fixture.InterfaceComponentAndInput();
}
TEST_CASE("AngelscriptGame.Game.ActorPropertyInterface.InterfaceSpawnAndQuery", "[Game][ActorPropertyInterface]")
{
	OriginalActorPropertyInterfaceCoveragePrivate::FActorPropertyInterfaceFixture Fixture;
	Fixture.InterfaceSpawnAndQuery();
}
#endif
