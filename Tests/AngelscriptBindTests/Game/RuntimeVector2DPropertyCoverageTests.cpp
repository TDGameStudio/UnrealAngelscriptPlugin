#include "BindTestHarness.h"
#include "Game/HeadlessGameWorld.h"
#include "Bindings/RuntimeBoundValueTestInvokers.h"
#include "Bindings/RuntimeTestPropertyPaths.h"
#include "GameFramework/Actor.h"

#if WITH_ANGELSCRIPT_TESTS

using namespace AngelscriptBoundValueTest;
using namespace AngelscriptTestPropertyPaths;

struct FBindFixture_RuntimeVector2DPropertyCoverageTests_Vector2DPropertyCoverage_0 : ::AngelscriptBindTest::FBindTestFixtureBase
{
	using Vector2DPropertyCoverage = FBindFixture_RuntimeVector2DPropertyCoverageTests_Vector2DPropertyCoverage_0;

	static UClass* CompileVector2DPropertyClass(FRuntimeLiteralFixture& Runtime, const TCHAR* File, const FString& Source, const TCHAR* Name)
	{
		FCompileObservation Observation;
		const FName ModuleName(*FPaths::GetBaseFilename(File));
		return Runtime.Compile(ModuleName, File, Source, Observation) ? Runtime.CompiledOwner->FindScriptClass(Name) : nullptr;
	}

	static bool BeginVector2DPropertyPlay(FRuntimeLiteralFixture& Runtime, AActor& Actor)
	{
		auto* Owner = FAngelscriptEngine::TryGetByScriptEngine(Runtime.CompiledOwner->GetScriptEngine());
		if (!Runtime.Test.TestNotNull(TEXT("Find the Runtime for actor BeginPlay"), Owner)) return false;
		FAngelscriptEngineScope Scope(*Owner, &Actor);
		if (!Actor.HasActorBegunPlay()) Actor.DispatchBeginPlay();
		return Actor.HasActorBegunPlay();
	}

	void FVector2DDeclarationDefaults()
	{
		FRuntimeLiteralFixture Runtime(*TestRunner);
		const FString Source = TEXT(R"AS(
			UCLASS()
			class ACoverageFVector2DDefaultsActor : AActor
			{
				UPROPERTY()
				FVector2D ZeroVec = FVector2D::ZeroVector;

				UPROPERTY()
				FVector2D OneVec = FVector2D(1, 1);

				UPROPERTY()
				FVector2D CustomVec = FVector2D(5, 10);

				UPROPERTY()
				FVector2D NoDefaultVec;

				UPROPERTY()
				FVector2D UnitXVec = FVector2D(1, 0);
			}
			)AS");
		UClass* ScriptClass = CompileVector2DPropertyClass(Runtime, TEXT("ASCoverageFVector2DPropertyDefaults.as"), Source, TEXT("ACoverageFVector2DDefaultsActor"));
		ASSERT_THAT(IsNotNull(ScriptClass, TEXT("FVector2D-defaults actor class should compile")));

		FActorTestSpawner Spawner;
		Spawner.InitializeGameSubsystems();
		if (!ScriptClass) return;
		ASSERT_THAT(IsTrue(ScriptClass->IsChildOf(AActor::StaticClass())));
		AActor* Actor = &Spawner.SpawnActorAt<AActor>(FVector::ZeroVector, FRotator::ZeroRotator, FActorSpawnParameters(), ScriptClass);
		ASSERT_THAT(IsNotNull(Actor, TEXT("FVector2D-defaults actor should spawn")));

		// Zero vector
		VerifyByPath<FDoubleProperty, double>(*TestRunner, Actor, TEXT("ZeroVec.X"), 0.0, TEXT("FVector2D::ZeroVector.X"));
		VerifyByPath<FDoubleProperty, double>(*TestRunner, Actor, TEXT("ZeroVec.Y"), 0.0, TEXT("FVector2D::ZeroVector.Y"));

		// One vector
		VerifyByPath<FDoubleProperty, double>(*TestRunner, Actor, TEXT("OneVec.X"), 1.0, TEXT("FVector2D(1,1).X"));
		VerifyByPath<FDoubleProperty, double>(*TestRunner, Actor, TEXT("OneVec.Y"), 1.0, TEXT("FVector2D(1,1).Y"));

		// Custom vector
		VerifyByPath<FDoubleProperty, double>(*TestRunner, Actor, TEXT("CustomVec.X"), 5.0, TEXT("FVector2D custom X"));
		VerifyByPath<FDoubleProperty, double>(*TestRunner, Actor, TEXT("CustomVec.Y"), 10.0, TEXT("FVector2D custom Y"));

		// No default (should be zero)
		VerifyByPath<FDoubleProperty, double>(*TestRunner, Actor, TEXT("NoDefaultVec.X"), 0.0, TEXT("FVector2D no default X"));
		VerifyByPath<FDoubleProperty, double>(*TestRunner, Actor, TEXT("NoDefaultVec.Y"), 0.0, TEXT("FVector2D no default Y"));

		// Unit X vector
		VerifyByPath<FDoubleProperty, double>(*TestRunner, Actor, TEXT("UnitXVec.X"), 1.0, TEXT("FVector2D unit X.X"));
		VerifyByPath<FDoubleProperty, double>(*TestRunner, Actor, TEXT("UnitXVec.Y"), 0.0, TEXT("FVector2D unit X.Y"));
	}

	// -------------------------------------------------------------------------
	// FVector2D write round-trip: SetByPath → read back.
	// -------------------------------------------------------------------------
	void FVector2DWriteRoundTrip()
	{
		FRuntimeLiteralFixture Runtime(*TestRunner);
		const FString Source = TEXT(R"AS(
			UCLASS()
			class ACoverageFVector2DWriteActor : AActor
			{
				UPROPERTY()
				FVector2D VectorValue;
			}
			)AS");
		UClass* ScriptClass = CompileVector2DPropertyClass(Runtime, TEXT("ASCoverageFVector2DPropertyWriteRoundTrip.as"), Source, TEXT("ACoverageFVector2DWriteActor"));
		ASSERT_THAT(IsNotNull(ScriptClass, TEXT("FVector2D-write actor class should compile")));

		FActorTestSpawner Spawner;
		Spawner.InitializeGameSubsystems();
		if (!ScriptClass) return;
		ASSERT_THAT(IsTrue(ScriptClass->IsChildOf(AActor::StaticClass())));
		AActor* Actor = &Spawner.SpawnActorAt<AActor>(FVector::ZeroVector, FRotator::ZeroRotator, FActorSpawnParameters(), ScriptClass);
		ASSERT_THAT(IsNotNull(Actor, TEXT("FVector2D-write actor should spawn")));

		// Write positive values
		ASSERT_THAT(IsTrue(WriteNativePropertyAtPath<FDoubleProperty, double>(*TestRunner, Actor, TEXT("VectorValue.X"), 100.0)));
		ASSERT_THAT(IsTrue(WriteNativePropertyAtPath<FDoubleProperty, double>(*TestRunner, Actor, TEXT("VectorValue.Y"), 200.0)));
		VerifyByPath<FDoubleProperty, double>(*TestRunner, Actor, TEXT("VectorValue.X"), 100.0, TEXT("FVector2D write X"));
		VerifyByPath<FDoubleProperty, double>(*TestRunner, Actor, TEXT("VectorValue.Y"), 200.0, TEXT("FVector2D write Y"));

		// Write negative values
		ASSERT_THAT(IsTrue(WriteNativePropertyAtPath<FDoubleProperty, double>(*TestRunner, Actor, TEXT("VectorValue.X"), -50.0)));
		ASSERT_THAT(IsTrue(WriteNativePropertyAtPath<FDoubleProperty, double>(*TestRunner, Actor, TEXT("VectorValue.Y"), -75.0)));
		VerifyByPath<FDoubleProperty, double>(*TestRunner, Actor, TEXT("VectorValue.X"), -50.0, TEXT("FVector2D write negative X"));
		VerifyByPath<FDoubleProperty, double>(*TestRunner, Actor, TEXT("VectorValue.Y"), -75.0, TEXT("FVector2D write negative Y"));

		// Write zero
		ASSERT_THAT(IsTrue(WriteNativePropertyAtPath<FDoubleProperty, double>(*TestRunner, Actor, TEXT("VectorValue.X"), 0.0)));
		ASSERT_THAT(IsTrue(WriteNativePropertyAtPath<FDoubleProperty, double>(*TestRunner, Actor, TEXT("VectorValue.Y"), 0.0)));
		VerifyByPath<FDoubleProperty, double>(*TestRunner, Actor, TEXT("VectorValue.X"), 0.0, TEXT("FVector2D write zero X"));
		VerifyByPath<FDoubleProperty, double>(*TestRunner, Actor, TEXT("VectorValue.Y"), 0.0, TEXT("FVector2D write zero Y"));
	}

	// -------------------------------------------------------------------------
	// FVector2D containers: TArray.
	// -------------------------------------------------------------------------
	void FVector2DContainerProperties()
	{
		FRuntimeLiteralFixture Runtime(*TestRunner);
		const FString Source = TEXT(R"AS(
			UCLASS()
			class ACoverageFVector2DContainerActor : AActor
			{
				UPROPERTY()
				TArray<FVector2D> VectorArray;

				UPROPERTY()
				TMap<int, FVector2D> IntToVectorMap;

				UFUNCTION(BlueprintOverride)
				void BeginPlay()
				{
					VectorArray.Add(FVector2D(1, 0));
					VectorArray.Add(FVector2D(0, 1));
					VectorArray.Add(FVector2D(1, 1));

					IntToVectorMap.Add(1, FVector2D(10, 20));
					IntToVectorMap.Add(2, FVector2D(30, 40));
					IntToVectorMap.Add(3, FVector2D::ZeroVector);
				}
			}
			)AS");
		UClass* ScriptClass = CompileVector2DPropertyClass(Runtime, TEXT("ASCoverageFVector2DPropertyContainer.as"), Source, TEXT("ACoverageFVector2DContainerActor"));
		ASSERT_THAT(IsNotNull(ScriptClass, TEXT("FVector2D-container actor class should compile")));

		FActorTestSpawner Spawner;
		Spawner.InitializeGameSubsystems();
		if (!ScriptClass) return;
		ASSERT_THAT(IsTrue(ScriptClass->IsChildOf(AActor::StaticClass())));
		AActor* Actor = &Spawner.SpawnActorAt<AActor>(FVector::ZeroVector, FRotator::ZeroRotator, FActorSpawnParameters(), ScriptClass);
		ASSERT_THAT(IsNotNull(Actor, TEXT("FVector2D-container actor should spawn")));
		ASSERT_THAT(IsTrue(BeginVector2DPropertyPlay(Runtime, *Actor)));

		// TArray<FVector2D>
		{
			int32 Length = 0;
			ASSERT_THAT(IsTrue(GetArrayNumByPath(*TestRunner, Actor, TEXT("VectorArray"), Length)));
			ASSERT_THAT(AreEqual(3, Length, TEXT("TArray<FVector2D> should have 3 elements")));

			VerifyByPath<FDoubleProperty, double>(*TestRunner, Actor, TEXT("VectorArray[0].X"), 1.0, TEXT("TArray<FVector2D>[0].X"));
			VerifyByPath<FDoubleProperty, double>(*TestRunner, Actor, TEXT("VectorArray[0].Y"), 0.0, TEXT("TArray<FVector2D>[0].Y"));
			VerifyByPath<FDoubleProperty, double>(*TestRunner, Actor, TEXT("VectorArray[1].Y"), 1.0, TEXT("TArray<FVector2D>[1].Y"));
			VerifyByPath<FDoubleProperty, double>(*TestRunner, Actor, TEXT("VectorArray[2].X"), 1.0, TEXT("TArray<FVector2D>[2].X"));
			VerifyByPath<FDoubleProperty, double>(*TestRunner, Actor, TEXT("VectorArray[2].Y"), 1.0, TEXT("TArray<FVector2D>[2].Y"));
		}

		// TMap<int, FVector2D>
		{
			int32 Count = 0;
			ASSERT_THAT(IsTrue(CountNativeMapAtPath(*TestRunner, Actor, TEXT("IntToVectorMap"), Count)));
			ASSERT_THAT(AreEqual(3, Count, TEXT("TMap<int,FVector2D> should have 3 entries")));

			FVector2D MapValue = FVector2D::ZeroVector;
			ASSERT_THAT(IsTrue(ReadIntStructMapValueAtPath(*TestRunner, Actor, TEXT("IntToVectorMap"), 1, MapValue)));
			ASSERT_THAT(IsNear(10.0, MapValue.X, 0.001, TEXT("TMap<int,FVector2D>[1].X")));
			ASSERT_THAT(IsNear(20.0, MapValue.Y, 0.001, TEXT("TMap<int,FVector2D>[1].Y")));

			ASSERT_THAT(IsTrue(ReadIntStructMapValueAtPath(*TestRunner, Actor, TEXT("IntToVectorMap"), 3, MapValue)));
			ASSERT_THAT(IsNear(0.0, MapValue.X, 0.001, TEXT("TMap<int,FVector2D>[3].X (ZeroVector)")));
		}
	}
};

TEST_CASE("AngelscriptBind.Game.Vector2DPropertyCoverage.FVector2DDeclarationDefaults", "[Game][Vector2DPropertyCoverage]")
{
	FBindFixture_RuntimeVector2DPropertyCoverageTests_Vector2DPropertyCoverage_0 FixtureInstance;
	FixtureInstance.FVector2DDeclarationDefaults();
}
TEST_CASE("AngelscriptBind.Game.Vector2DPropertyCoverage.FVector2DWriteRoundTrip", "[Game][Vector2DPropertyCoverage]")
{
	FBindFixture_RuntimeVector2DPropertyCoverageTests_Vector2DPropertyCoverage_0 FixtureInstance;
	FixtureInstance.FVector2DWriteRoundTrip();
}
TEST_CASE("AngelscriptBind.Game.Vector2DPropertyCoverage.FVector2DContainerProperties", "[Game][Vector2DPropertyCoverage]")
{
	FBindFixture_RuntimeVector2DPropertyCoverageTests_Vector2DPropertyCoverage_0 FixtureInstance;
	FixtureInstance.FVector2DContainerProperties();
}


#endif
