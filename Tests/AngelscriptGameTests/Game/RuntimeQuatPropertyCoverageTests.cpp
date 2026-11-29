#include "BindTestHarness.h"
#include "Game/HeadlessGameWorld.h"
#include "Bindings/RuntimeBoundValueTestInvokers.h"
#include "Bindings/RuntimeTestPropertyPaths.h"
#include "GameFramework/Actor.h"

#if WITH_ANGELSCRIPT_TESTS

using namespace AngelscriptBoundValueTest;
using namespace AngelscriptTestPropertyPaths;

struct FBindFixture_RuntimeQuatPropertyCoverageTests_QuatPropertyCoverage_0 : ::AngelscriptBindTest::FBindTestFixtureBase
{
	using QuatPropertyCoverage = FBindFixture_RuntimeQuatPropertyCoverageTests_QuatPropertyCoverage_0;

	static UClass* CompileQuatPropertyClass(FRuntimeLiteralFixture& Runtime, const TCHAR* File, const FString& Source, const TCHAR* Name)
	{
		FCompileObservation Observation;
		const FName ModuleName(*FPaths::GetBaseFilename(File));
		return Runtime.Compile(ModuleName, File, Source, Observation) ? Runtime.CompiledOwner->FindScriptClass(Name) : nullptr;
	}

	static bool BeginQuatPropertyPlay(FRuntimeLiteralFixture& Runtime, AActor& Actor)
	{
		auto* Owner = FAngelscriptEngine::TryGetByScriptEngine(Runtime.CompiledOwner->GetScriptEngine());
		if (!Runtime.Test.TestNotNull(TEXT("Find the Runtime for actor BeginPlay"), Owner)) return false;
		FAngelscriptEngineScope Scope(*Owner, &Actor);
		if (!Actor.HasActorBegunPlay()) Actor.DispatchBeginPlay();
		return Actor.HasActorBegunPlay();
	}

	template<typename Property, typename T>
	static bool GetByPath(FAutomationTestBase& Test, const UObject* Object, const TCHAR* Path, T& Out)
	{
		const FProperty* Field = nullptr;
		const void* Value = nullptr;
		if (!Test.TestTrue(Path, ResolvePropertyPath(Object, Path, Field, Value))) return false;
		const auto* Typed = CastField<Property>(Field);
		if (!Test.TestNotNull(Path, Typed)) return false;
		Out = Typed->GetPropertyValue(Value);
		return true;
	}

	template<typename T>
	static bool GetStructByPath(FAutomationTestBase& Test, const UObject* Object, const TCHAR* Path, T& Out)
	{
		const FProperty* Field = nullptr;
		const void* Value = nullptr;
		if (!Test.TestTrue(Path, ResolvePropertyPath(Object, Path, Field, Value))) return false;
		const auto* Struct = FindTypedBoundProperty<T>(Field);
		if (!Test.TestNotNull(Path, Struct)) return false;
		Struct->CopyCompleteValue(&Out, Value);
		return true;
	}

	void FQuatDeclarationInitializersHonorAuthoredValues()
	{
		FRuntimeLiteralFixture Runtime(*TestRunner);
		const FString Source = TEXT(R"AS(
			UCLASS()
			class ACoverageFQuatDefaultsActor : AActor
			{
				UPROPERTY()
				FQuat IdentityQuat = FQuat::Identity;

				UPROPERTY()
				FQuat CustomQuat = FQuat(0, 0, 0.707107, 0.707107);

				UPROPERTY()
				FQuat NoDefaultQuat;

				UPROPERTY()
				FQuat FromRotator = FQuat(FRotator(0, 90, 0));
			}
			)AS");
		UClass* ScriptClass = CompileQuatPropertyClass(Runtime, TEXT("ASCoverageFQuatPropertyDefaults.as"), Source, TEXT("ACoverageFQuatDefaultsActor"));
		ASSERT_THAT(IsNotNull(ScriptClass, TEXT("FQuat-defaults actor class should compile")));

		FActorTestSpawner Spawner;
		Spawner.InitializeGameSubsystems();
		if (!ScriptClass) return;
		ASSERT_THAT(IsTrue(ScriptClass->IsChildOf(AActor::StaticClass())));
		AActor* Actor = &Spawner.SpawnActorAt<AActor>(FVector::ZeroVector, FRotator::ZeroRotator, FActorSpawnParameters(), ScriptClass);
		ASSERT_THAT(IsNotNull(Actor, TEXT("FQuat-defaults actor should spawn")));

		// Identity quaternion
		VerifyByPath<FDoubleProperty, double>(*TestRunner, Actor, TEXT("IdentityQuat.X"), 0.0, TEXT("FQuat::Identity.X"));
		VerifyByPath<FDoubleProperty, double>(*TestRunner, Actor, TEXT("IdentityQuat.Y"), 0.0, TEXT("FQuat::Identity.Y"));
		VerifyByPath<FDoubleProperty, double>(*TestRunner, Actor, TEXT("IdentityQuat.Z"), 0.0, TEXT("FQuat::Identity.Z"));
		VerifyByPath<FDoubleProperty, double>(*TestRunner, Actor, TEXT("IdentityQuat.W"), 1.0, TEXT("FQuat::Identity.W"));

		// The explicit component constructor is applied to the reflected field.
		VerifyByPath<FDoubleProperty, double>(*TestRunner, Actor, TEXT("CustomQuat.X"), 0.0,
			TEXT("FQuat authored constructor default X"));
		VerifyByPath<FDoubleProperty, double>(*TestRunner, Actor, TEXT("CustomQuat.Z"), 0.707107,
			TEXT("FQuat authored constructor default Z"));
		VerifyByPath<FDoubleProperty, double>(*TestRunner, Actor, TEXT("CustomQuat.W"), 0.707107,
			TEXT("FQuat authored constructor default W"));

		// No default (should be identity)
		VerifyByPath<FDoubleProperty, double>(*TestRunner, Actor, TEXT("NoDefaultQuat.X"), 0.0, TEXT("FQuat no default X"));
		VerifyByPath<FDoubleProperty, double>(*TestRunner, Actor, TEXT("NoDefaultQuat.W"), 1.0, TEXT("FQuat no default W"));

		// The explicit rotator constructor is applied to the reflected field.
		VerifyByPath<FDoubleProperty, double>(*TestRunner, Actor, TEXT("FromRotator.Z"), 0.707107,
			TEXT("FQuat authored FRotator default Z"));
		VerifyByPath<FDoubleProperty, double>(*TestRunner, Actor, TEXT("FromRotator.W"), 0.707107,
			TEXT("FQuat authored FRotator default W"));
	}

	// -------------------------------------------------------------------------
	// FQuat write round-trip: SetByPath → read back.
	// -------------------------------------------------------------------------
	void FQuatWriteRoundTrip()
	{
		FRuntimeLiteralFixture Runtime(*TestRunner);
		const FString Source = TEXT(R"AS(
			UCLASS()
			class ACoverageFQuatWriteActor : AActor
			{
				UPROPERTY()
				FQuat QuatValue;
			}
			)AS");
		UClass* ScriptClass = CompileQuatPropertyClass(Runtime, TEXT("ASCoverageFQuatPropertyWriteRoundTrip.as"), Source, TEXT("ACoverageFQuatWriteActor"));
		ASSERT_THAT(IsNotNull(ScriptClass, TEXT("FQuat-write actor class should compile")));

		FActorTestSpawner Spawner;
		Spawner.InitializeGameSubsystems();
		if (!ScriptClass) return;
		ASSERT_THAT(IsTrue(ScriptClass->IsChildOf(AActor::StaticClass())));
		AActor* Actor = &Spawner.SpawnActorAt<AActor>(FVector::ZeroVector, FRotator::ZeroRotator, FActorSpawnParameters(), ScriptClass);
		ASSERT_THAT(IsNotNull(Actor, TEXT("FQuat-write actor should spawn")));

		// Write custom values (set components individually)
		ASSERT_THAT(IsTrue(WriteNativePropertyAtPath<FDoubleProperty, double>(*TestRunner, Actor, TEXT("QuatValue.X"), 0.1)));
		ASSERT_THAT(IsTrue(WriteNativePropertyAtPath<FDoubleProperty, double>(*TestRunner, Actor, TEXT("QuatValue.Y"), 0.2)));
		ASSERT_THAT(IsTrue(WriteNativePropertyAtPath<FDoubleProperty, double>(*TestRunner, Actor, TEXT("QuatValue.Z"), 0.3)));
		ASSERT_THAT(IsTrue(WriteNativePropertyAtPath<FDoubleProperty, double>(*TestRunner, Actor, TEXT("QuatValue.W"), 0.9)));
		VerifyByPath<FDoubleProperty, double>(*TestRunner, Actor, TEXT("QuatValue.X"), 0.1, TEXT("FQuat write X"));
		VerifyByPath<FDoubleProperty, double>(*TestRunner, Actor, TEXT("QuatValue.Y"), 0.2, TEXT("FQuat write Y"));
		VerifyByPath<FDoubleProperty, double>(*TestRunner, Actor, TEXT("QuatValue.Z"), 0.3, TEXT("FQuat write Z"));
		VerifyByPath<FDoubleProperty, double>(*TestRunner, Actor, TEXT("QuatValue.W"), 0.9, TEXT("FQuat write W"));

		// Write identity quaternion
		ASSERT_THAT(IsTrue(WriteNativePropertyAtPath<FDoubleProperty, double>(*TestRunner, Actor, TEXT("QuatValue.X"), 0.0)));
		ASSERT_THAT(IsTrue(WriteNativePropertyAtPath<FDoubleProperty, double>(*TestRunner, Actor, TEXT("QuatValue.Y"), 0.0)));
		ASSERT_THAT(IsTrue(WriteNativePropertyAtPath<FDoubleProperty, double>(*TestRunner, Actor, TEXT("QuatValue.Z"), 0.0)));
		ASSERT_THAT(IsTrue(WriteNativePropertyAtPath<FDoubleProperty, double>(*TestRunner, Actor, TEXT("QuatValue.W"), 1.0)));
		VerifyByPath<FDoubleProperty, double>(*TestRunner, Actor, TEXT("QuatValue.W"), 1.0, TEXT("FQuat write identity W"));
	}

	// -------------------------------------------------------------------------
	// FQuat containers: TArray.
	// -------------------------------------------------------------------------
	void FQuatContainerProperties()
	{
		FRuntimeLiteralFixture Runtime(*TestRunner);
		const FString Source = TEXT(R"AS(
			UCLASS()
			class ACoverageFQuatContainerActor : AActor
			{
				UPROPERTY()
				TArray<FQuat> QuatArray;

				UPROPERTY()
				TMap<int, FQuat> IntToQuatMap;

				UFUNCTION(BlueprintOverride)
				void BeginPlay()
				{
					QuatArray.Add(FQuat::Identity);
					QuatArray.Add(FQuat(FRotator(0, 90, 0)));
					QuatArray.Add(FQuat(FRotator(90, 0, 0)));

					IntToQuatMap.Add(1, FQuat::Identity);
					IntToQuatMap.Add(2, FQuat(FRotator(0, 45, 0)));
					IntToQuatMap.Add(3, FQuat(FRotator(45, 0, 0)));
				}
			}
			)AS");
		UClass* ScriptClass = CompileQuatPropertyClass(Runtime, TEXT("ASCoverageFQuatPropertyContainer.as"), Source, TEXT("ACoverageFQuatContainerActor"));
		ASSERT_THAT(IsNotNull(ScriptClass, TEXT("FQuat-container actor class should compile")));

		FActorTestSpawner Spawner;
		Spawner.InitializeGameSubsystems();
		if (!ScriptClass) return;
		ASSERT_THAT(IsTrue(ScriptClass->IsChildOf(AActor::StaticClass())));
		AActor* Actor = &Spawner.SpawnActorAt<AActor>(FVector::ZeroVector, FRotator::ZeroRotator, FActorSpawnParameters(), ScriptClass);
		ASSERT_THAT(IsNotNull(Actor, TEXT("FQuat-container actor should spawn")));
		ASSERT_THAT(IsTrue(BeginQuatPropertyPlay(Runtime, *Actor)));

		// TArray<FQuat>
		{
			int32 Length = 0;
			ASSERT_THAT(IsTrue(GetArrayNumByPath(*TestRunner, Actor, TEXT("QuatArray"), Length)));
			ASSERT_THAT(AreEqual(3, Length, TEXT("TArray<FQuat> should have 3 elements")));

			VerifyByPath<FDoubleProperty, double>(*TestRunner, Actor, TEXT("QuatArray[0].W"), 1.0, TEXT("TArray<FQuat>[0].W (Identity)"));

			double Quat1Z = 0.0;
			ASSERT_THAT(IsTrue(GetByPath<FDoubleProperty, double>(*TestRunner, Actor, TEXT("QuatArray[1].Z"), Quat1Z)));
			TestRunner->TestTrue(TEXT("TArray<FQuat>[1].Z (90 yaw) non-zero"), FMath::Abs(Quat1Z) > 0.5);
		}

		// TMap<int, FQuat>
		{
			int32 Count = 0;
			ASSERT_THAT(IsTrue(CountNativeMapAtPath(*TestRunner, Actor, TEXT("IntToQuatMap"), Count)));
			ASSERT_THAT(AreEqual(3, Count, TEXT("TMap<int,FQuat> should have 3 entries")));

			FQuat MapValue = FQuat::Identity;
			ASSERT_THAT(IsTrue(ReadIntStructMapValueAtPath(*TestRunner, Actor, TEXT("IntToQuatMap"), 1, MapValue)));
			ASSERT_THAT(IsTrue(MapValue.Equals(FQuat::Identity, 0.001), TEXT("TMap<int,FQuat>[1] should preserve FQuat::Identity")));

			ASSERT_THAT(IsTrue(ReadIntStructMapValueAtPath(*TestRunner, Actor, TEXT("IntToQuatMap"), 2, MapValue)));
			ASSERT_THAT(IsTrue(MapValue.Equals(FQuat(FRotator(0, 45, 0)), 0.001), TEXT("TMap<int,FQuat>[2] should preserve 45 yaw")));
		}
	}

	void FQuatClassMemberRuntimeFlow()
	{
		FRuntimeLiteralFixture Runtime(*TestRunner);
		const FString Source = TEXT(R"AS(
			UCLASS()
			class ACoverageFQuatRuntimeFlowActor : AActor
			{
				UPROPERTY()
				FQuat CurrentQuat = FQuat::Identity;

				UPROPERTY()
				FQuat CopyConstructedQuat;

				UPROPERTY()
				FQuat AssignedQuat;

				UPROPERTY()
				FQuat InverseQuat;

				UPROPERTY()
				FVector RotatedForward;

				UPROPERTY()
				TArray<FQuat> History;

				UPROPERTY()
				bool bCopyEqualsAssigned = false;

				UPROPERTY()
				bool bInverseComposesToIdentity = false;

				UPROPERTY()
				bool bHistoryPreservesValues = false;

				UFUNCTION(BlueprintOverride)
				void BeginPlay()
				{
					const FQuat LocalTurn = FQuat(FVector::UpVector, 1.5707963267948966);
					CurrentQuat = LocalTurn;
					CopyConstructedQuat = FQuat(CurrentQuat);
					AssignedQuat = FQuat::Identity;
					AssignedQuat = CopyConstructedQuat;
					InverseQuat = CurrentQuat.Inverse();
					RotatedForward = CurrentQuat.RotateVector(FVector::ForwardVector);

					History.Add(FQuat::Identity);
					History.Add(CurrentQuat);
					History.Add(InverseQuat);

					bCopyEqualsAssigned = CopyConstructedQuat == AssignedQuat;
					bInverseComposesToIdentity = (CurrentQuat * InverseQuat).IsIdentity(0.001);
					bHistoryPreservesValues = History.Num() == 3
						&& History[1].Equals(CurrentQuat, 0.001)
						&& History[2].Equals(InverseQuat, 0.001);
				}
			}
			)AS");
		UClass* ScriptClass = CompileQuatPropertyClass(Runtime, TEXT("ASCoverageFQuatPropertyRuntimeFlow.as"), Source, TEXT("ACoverageFQuatRuntimeFlowActor"));
		ASSERT_THAT(IsNotNull(ScriptClass, TEXT("FQuat runtime-flow actor class should compile")));
		if (ScriptClass == nullptr)
		{
			return;
		}

		FActorTestSpawner Spawner;
		Spawner.InitializeGameSubsystems();
		if (!ScriptClass) return;
		ASSERT_THAT(IsTrue(ScriptClass->IsChildOf(AActor::StaticClass())));
		AActor* Actor = &Spawner.SpawnActorAt<AActor>(FVector::ZeroVector, FRotator::ZeroRotator, FActorSpawnParameters(), ScriptClass);
		ASSERT_THAT(IsNotNull(Actor, TEXT("FQuat runtime-flow actor should spawn")));
		if (Actor == nullptr)
		{
			return;
		}
		ASSERT_THAT(IsTrue(BeginQuatPropertyPlay(Runtime, *Actor)));

		FQuat Current = FQuat::Identity;
		ASSERT_THAT(IsTrue(GetStructByPath<FQuat>(*TestRunner, Actor, TEXT("CurrentQuat"), Current),
			TEXT("CurrentQuat should be readable as full FQuat struct")));
		ASSERT_THAT(IsTrue(Current.Equals(FQuat(FVector::UpVector, UE_DOUBLE_HALF_PI), 0.001),
			TEXT("class member FQuat should accept assignment from local const FQuat")));

		FQuat Assigned = FQuat::Identity;
		ASSERT_THAT(IsTrue(GetStructByPath<FQuat>(*TestRunner, Actor, TEXT("AssignedQuat"), Assigned),
			TEXT("AssignedQuat should be readable as full FQuat struct")));
		ASSERT_THAT(IsTrue(Assigned.Equals(Current, 0.001),
			TEXT("class member FQuat should preserve copy construction and assignment")));

		FVector RotatedForward = FVector::ZeroVector;
		ASSERT_THAT(IsTrue(GetStructByPath<FVector>(*TestRunner, Actor, TEXT("RotatedForward"), RotatedForward),
			TEXT("RotatedForward should be readable as full FVector struct")));
		ASSERT_THAT(IsTrue(RotatedForward.Equals(FVector::RightVector, 0.001),
			TEXT("class member FQuat should rotate FVector during BeginPlay")));

		int32 HistoryCount = 0;
		ASSERT_THAT(IsTrue(GetArrayNumByPath(*TestRunner, Actor, TEXT("History"), HistoryCount),
			TEXT("History TArray<FQuat> length should resolve")));
		ASSERT_THAT(AreEqual(3, HistoryCount, TEXT("History TArray<FQuat> should contain three elements")));
		ASSERT_THAT(IsTrue(VerifyByPath<FDoubleProperty, double>(*TestRunner, Actor, TEXT("History[0].W"), 1.0,
			TEXT("History[0] should store FQuat::Identity"))));

		double CurrentZ = 0.0;
		double History1Z = 0.0;
		ASSERT_THAT(IsTrue(GetByPath<FDoubleProperty, double>(*TestRunner, Actor, TEXT("CurrentQuat.Z"), CurrentZ),
			TEXT("CurrentQuat.Z should be readable through nested path")));
		ASSERT_THAT(IsTrue(GetByPath<FDoubleProperty, double>(*TestRunner, Actor, TEXT("History[1].Z"), History1Z),
			TEXT("History[1].Z should be readable through nested array path")));
		ASSERT_THAT(IsTrue(FMath::IsNearlyEqual(History1Z, CurrentZ, 0.001),
			TEXT("TArray<FQuat> element should preserve class member quaternion value")));

		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("bCopyEqualsAssigned"), true,
			TEXT("FQuat copy/assignment comparison result should be reflected"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("bInverseComposesToIdentity"), true,
			TEXT("FQuat inverse composition result should be reflected"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("bHistoryPreservesValues"), true,
			TEXT("TArray<FQuat> preservation result should be reflected"))));
	}
};

TEST_CASE("AngelscriptBind.Game.QuatPropertyCoverage.FQuatDeclarationInitializersHonorAuthoredValues", "[Game][QuatPropertyCoverage]")
{
	FBindFixture_RuntimeQuatPropertyCoverageTests_QuatPropertyCoverage_0 FixtureInstance;
	FixtureInstance.FQuatDeclarationInitializersHonorAuthoredValues();
}
TEST_CASE("AngelscriptBind.Game.QuatPropertyCoverage.FQuatWriteRoundTrip", "[Game][QuatPropertyCoverage]")
{
	FBindFixture_RuntimeQuatPropertyCoverageTests_QuatPropertyCoverage_0 FixtureInstance;
	FixtureInstance.FQuatWriteRoundTrip();
}
TEST_CASE("AngelscriptBind.Game.QuatPropertyCoverage.FQuatContainerProperties", "[Game][QuatPropertyCoverage]")
{
	FBindFixture_RuntimeQuatPropertyCoverageTests_QuatPropertyCoverage_0 FixtureInstance;
	FixtureInstance.FQuatContainerProperties();
}
TEST_CASE("AngelscriptBind.Game.QuatPropertyCoverage.FQuatClassMemberRuntimeFlow", "[Game][QuatPropertyCoverage]")
{
	FBindFixture_RuntimeQuatPropertyCoverageTests_QuatPropertyCoverage_0 FixtureInstance;
	FixtureInstance.FQuatClassMemberRuntimeFlow();
}


#endif
