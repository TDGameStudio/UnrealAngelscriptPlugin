#include "CQTest.h"
#include "RuntimeBoundValueTestInvokers.h"
#include "RuntimeTestPropertyPaths.h"
#include "Components/ActorTestSpawner.h"
#include "GameFramework/Actor.h"

#if WITH_EDITOR && WITH_ANGELSCRIPT_TESTS && WITH_DEV_AUTOMATION_TESTS

using namespace AngelscriptBoundValueTest;
using namespace AngelscriptTestPropertyPaths;

TEST_CLASS_WITH_FLAGS(RotatorPropertyCoverage, "Angelscript.UnitTest.Runtime",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
{
	static UClass* CompileRotatorPropertyClass(FRuntimeLiteralFixture& Runtime, const TCHAR* File, const FString& Source, const TCHAR* Name)
	{
		FCompileObservation Observation;
		const FName ModuleName(*FPaths::GetBaseFilename(File));
		return Runtime.Compile(ModuleName, File, Source, Observation) ? Runtime.CompiledOwner->FindScriptClass(Name) : nullptr;
	}

	static bool BeginRotatorPropertyPlay(FRuntimeLiteralFixture& Runtime, AActor& Actor)
	{
		auto* Owner = FAngelscriptEngine::TryGetByScriptEngine(Runtime.CompiledOwner->GetScriptEngine());
		if (!Runtime.Test.TestNotNull(TEXT("Find the Runtime for actor BeginPlay"), Owner)) return false;
		FAngelscriptEngineScope Scope(*Owner, &Actor);
		if (!Actor.HasActorBegunPlay()) Actor.DispatchBeginPlay();
		return Actor.HasActorBegunPlay();
	}

	TEST_METHOD(FRotatorDeclarationDefaults)
	{
		FRuntimeLiteralFixture Runtime(*TestRunner);
		const FString Source = TEXT(R"AS(
			UCLASS()
			class ACoverageFRotatorDefaultsActor : AActor
			{
				UPROPERTY()
				FRotator ZeroRot = FRotator::ZeroRotator;

				UPROPERTY()
				FRotator CustomRot = FRotator(10, 20, 30);

				UPROPERTY()
				FRotator NoDefaultRot;

				UPROPERTY()
				FRotator PitchOnly = FRotator(45, 0, 0);
			}
			)AS");
		UClass* ScriptClass = CompileRotatorPropertyClass(Runtime, TEXT("ASCoverageFRotatorPropertyDefaults.as"), Source, TEXT("ACoverageFRotatorDefaultsActor"));
		ASSERT_THAT(IsNotNull(ScriptClass, TEXT("FRotator-defaults actor class should compile")));

		FActorTestSpawner Spawner;
		Spawner.InitializeGameSubsystems();
		if (!ScriptClass) return;
		ASSERT_THAT(IsTrue(ScriptClass->IsChildOf(AActor::StaticClass())));
		AActor* Actor = &Spawner.SpawnActorAt<AActor>(FVector::ZeroVector, FRotator::ZeroRotator, FActorSpawnParameters(), ScriptClass);
		ASSERT_THAT(IsNotNull(Actor, TEXT("FRotator-defaults actor should spawn")));

		// Zero rotator
		VerifyByPath<FDoubleProperty, double>(*TestRunner, Actor, TEXT("ZeroRot.Pitch"), 0.0, TEXT("FRotator::ZeroRotator.Pitch"));
		VerifyByPath<FDoubleProperty, double>(*TestRunner, Actor, TEXT("ZeroRot.Yaw"), 0.0, TEXT("FRotator::ZeroRotator.Yaw"));
		VerifyByPath<FDoubleProperty, double>(*TestRunner, Actor, TEXT("ZeroRot.Roll"), 0.0, TEXT("FRotator::ZeroRotator.Roll"));

		// Custom rotator
		VerifyByPath<FDoubleProperty, double>(*TestRunner, Actor, TEXT("CustomRot.Pitch"), 10.0, TEXT("FRotator custom Pitch"));
		VerifyByPath<FDoubleProperty, double>(*TestRunner, Actor, TEXT("CustomRot.Yaw"), 20.0, TEXT("FRotator custom Yaw"));
		VerifyByPath<FDoubleProperty, double>(*TestRunner, Actor, TEXT("CustomRot.Roll"), 30.0, TEXT("FRotator custom Roll"));

		// No default (should be zero)
		VerifyByPath<FDoubleProperty, double>(*TestRunner, Actor, TEXT("NoDefaultRot.Pitch"), 0.0, TEXT("FRotator no default Pitch"));

		// Pitch only
		VerifyByPath<FDoubleProperty, double>(*TestRunner, Actor, TEXT("PitchOnly.Pitch"), 45.0, TEXT("FRotator PitchOnly Pitch"));
		VerifyByPath<FDoubleProperty, double>(*TestRunner, Actor, TEXT("PitchOnly.Yaw"), 0.0, TEXT("FRotator PitchOnly Yaw"));
		VerifyByPath<FDoubleProperty, double>(*TestRunner, Actor, TEXT("PitchOnly.Roll"), 0.0, TEXT("FRotator PitchOnly Roll"));
	}

	// -------------------------------------------------------------------------
	// FRotator write round-trip: SetByPath → read back.
	// -------------------------------------------------------------------------
	TEST_METHOD(FRotatorWriteRoundTrip)
	{
		FRuntimeLiteralFixture Runtime(*TestRunner);
		const FString Source = TEXT(R"AS(
			UCLASS()
			class ACoverageFRotatorWriteActor : AActor
			{
				UPROPERTY()
				FRotator RotatorValue;
			}
			)AS");
		UClass* ScriptClass = CompileRotatorPropertyClass(Runtime, TEXT("ASCoverageFRotatorPropertyWriteRoundTrip.as"), Source, TEXT("ACoverageFRotatorWriteActor"));
		ASSERT_THAT(IsNotNull(ScriptClass, TEXT("FRotator-write actor class should compile")));

		FActorTestSpawner Spawner;
		Spawner.InitializeGameSubsystems();
		if (!ScriptClass) return;
		ASSERT_THAT(IsTrue(ScriptClass->IsChildOf(AActor::StaticClass())));
		AActor* Actor = &Spawner.SpawnActorAt<AActor>(FVector::ZeroVector, FRotator::ZeroRotator, FActorSpawnParameters(), ScriptClass);
		ASSERT_THAT(IsNotNull(Actor, TEXT("FRotator-write actor should spawn")));

		// Write positive values (set components individually)
		ASSERT_THAT(IsTrue(WriteNativePropertyAtPath<FDoubleProperty, double>(*TestRunner, Actor, TEXT("RotatorValue.Pitch"), 45.0)));
		ASSERT_THAT(IsTrue(WriteNativePropertyAtPath<FDoubleProperty, double>(*TestRunner, Actor, TEXT("RotatorValue.Yaw"), 90.0)));
		ASSERT_THAT(IsTrue(WriteNativePropertyAtPath<FDoubleProperty, double>(*TestRunner, Actor, TEXT("RotatorValue.Roll"), 180.0)));
		VerifyByPath<FDoubleProperty, double>(*TestRunner, Actor, TEXT("RotatorValue.Pitch"), 45.0, TEXT("FRotator write Pitch"));
		VerifyByPath<FDoubleProperty, double>(*TestRunner, Actor, TEXT("RotatorValue.Yaw"), 90.0, TEXT("FRotator write Yaw"));
		VerifyByPath<FDoubleProperty, double>(*TestRunner, Actor, TEXT("RotatorValue.Roll"), 180.0, TEXT("FRotator write Roll"));

		// Write negative values
		ASSERT_THAT(IsTrue(WriteNativePropertyAtPath<FDoubleProperty, double>(*TestRunner, Actor, TEXT("RotatorValue.Pitch"), -30.0)));
		ASSERT_THAT(IsTrue(WriteNativePropertyAtPath<FDoubleProperty, double>(*TestRunner, Actor, TEXT("RotatorValue.Yaw"), -60.0)));
		ASSERT_THAT(IsTrue(WriteNativePropertyAtPath<FDoubleProperty, double>(*TestRunner, Actor, TEXT("RotatorValue.Roll"), -90.0)));
		VerifyByPath<FDoubleProperty, double>(*TestRunner, Actor, TEXT("RotatorValue.Pitch"), -30.0, TEXT("FRotator write negative Pitch"));

		// Write zero
		ASSERT_THAT(IsTrue(WriteNativePropertyAtPath<FDoubleProperty, double>(*TestRunner, Actor, TEXT("RotatorValue.Pitch"), 0.0)));
		ASSERT_THAT(IsTrue(WriteNativePropertyAtPath<FDoubleProperty, double>(*TestRunner, Actor, TEXT("RotatorValue.Yaw"), 0.0)));
		ASSERT_THAT(IsTrue(WriteNativePropertyAtPath<FDoubleProperty, double>(*TestRunner, Actor, TEXT("RotatorValue.Roll"), 0.0)));
		VerifyByPath<FDoubleProperty, double>(*TestRunner, Actor, TEXT("RotatorValue.Pitch"), 0.0, TEXT("FRotator write zero Pitch"));
	}

	// -------------------------------------------------------------------------
	// FRotator containers: TArray.
	// -------------------------------------------------------------------------
	TEST_METHOD(FRotatorContainerProperties)
	{
		FRuntimeLiteralFixture Runtime(*TestRunner);
		const FString Source = TEXT(R"AS(
			UCLASS()
			class ACoverageFRotatorContainerActor : AActor
			{
				UPROPERTY()
				TArray<FRotator> RotatorArray;

				UPROPERTY()
				TMap<int, FRotator> IntToRotatorMap;

				UFUNCTION(BlueprintOverride)
				void BeginPlay()
				{
					RotatorArray.Add(FRotator(0, 0, 0));
					RotatorArray.Add(FRotator(90, 0, 0));
					RotatorArray.Add(FRotator(0, 180, 0));

					IntToRotatorMap.Add(1, FRotator(45, 0, 0));
					IntToRotatorMap.Add(2, FRotator(0, 90, 0));
					IntToRotatorMap.Add(3, FRotator(0, 0, 45));
				}
			}
			)AS");
		UClass* ScriptClass = CompileRotatorPropertyClass(Runtime, TEXT("ASCoverageFRotatorPropertyContainer.as"), Source, TEXT("ACoverageFRotatorContainerActor"));
		ASSERT_THAT(IsNotNull(ScriptClass, TEXT("FRotator-container actor class should compile")));

		FActorTestSpawner Spawner;
		Spawner.InitializeGameSubsystems();
		if (!ScriptClass) return;
		ASSERT_THAT(IsTrue(ScriptClass->IsChildOf(AActor::StaticClass())));
		AActor* Actor = &Spawner.SpawnActorAt<AActor>(FVector::ZeroVector, FRotator::ZeroRotator, FActorSpawnParameters(), ScriptClass);
		ASSERT_THAT(IsNotNull(Actor, TEXT("FRotator-container actor should spawn")));
		ASSERT_THAT(IsTrue(BeginRotatorPropertyPlay(Runtime, *Actor)));

		// TArray<FRotator>
		{
			int32 Length = 0;
			ASSERT_THAT(IsTrue(GetArrayNumByPath(*TestRunner, Actor, TEXT("RotatorArray"), Length)));
			ASSERT_THAT(AreEqual(3, Length, TEXT("TArray<FRotator> should have 3 elements")));

			VerifyByPath<FDoubleProperty, double>(*TestRunner, Actor, TEXT("RotatorArray[0].Pitch"), 0.0, TEXT("TArray<FRotator>[0].Pitch"));
			VerifyByPath<FDoubleProperty, double>(*TestRunner, Actor, TEXT("RotatorArray[1].Pitch"), 90.0, TEXT("TArray<FRotator>[1].Pitch"));
			VerifyByPath<FDoubleProperty, double>(*TestRunner, Actor, TEXT("RotatorArray[2].Yaw"), 180.0, TEXT("TArray<FRotator>[2].Yaw"));
		}

		// TMap<int, FRotator>
		{
			int32 Count = 0;
			ASSERT_THAT(IsTrue(CountNativeMapAtPath(*TestRunner, Actor, TEXT("IntToRotatorMap"), Count)));
			ASSERT_THAT(AreEqual(3, Count, TEXT("TMap<int,FRotator> should have 3 entries")));

			FRotator MapValue = FRotator::ZeroRotator;
			ASSERT_THAT(IsTrue(ReadIntStructMapValueAtPath(*TestRunner, Actor, TEXT("IntToRotatorMap"), 1, MapValue)));
			ASSERT_THAT(IsNear(45.0, MapValue.Pitch, 0.001, TEXT("TMap<int,FRotator>[1].Pitch")));

			ASSERT_THAT(IsTrue(ReadIntStructMapValueAtPath(*TestRunner, Actor, TEXT("IntToRotatorMap"), 2, MapValue)));
			ASSERT_THAT(IsNear(90.0, MapValue.Yaw, 0.001, TEXT("TMap<int,FRotator>[2].Yaw")));

			ASSERT_THAT(IsTrue(ReadIntStructMapValueAtPath(*TestRunner, Actor, TEXT("IntToRotatorMap"), 3, MapValue)));
			ASSERT_THAT(IsNear(45.0, MapValue.Roll, 0.001, TEXT("TMap<int,FRotator>[3].Roll")));
		}
	}

	TEST_METHOD(FRotatorPropertySpecifierFlags)
	{
		FRuntimeLiteralFixture Runtime(*TestRunner);
		const FString Source = TEXT(R"AS(
			UCLASS()
			class ACoverageFRotatorSpecifierActor : AActor
			{
				UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Coverage|Rotator", meta = (ClampMin = "-180.0", ClampMax = "180.0"))
				FRotator EditableRotation = FRotator(10, -20, 30);

				UPROPERTY()
				TArray<FRotator> ReflectedRotators;

				UPROPERTY()
				TMap<int, FRotator> ReflectedRotatorMap;

				UFUNCTION(BlueprintOverride)
				void BeginPlay()
				{
					ReflectedRotators.Add(EditableRotation);
					ReflectedRotators.Add(FRotator::ZeroRotator);

					ReflectedRotatorMap.Add(7, FRotator(70, 80, 90));
				}
			}
			)AS");
		UClass* ScriptClass = CompileRotatorPropertyClass(Runtime, TEXT("ASCoverageFRotatorPropertySpecifierFlags.as"), Source, TEXT("ACoverageFRotatorSpecifierActor"));
		ASSERT_THAT(IsNotNull(ScriptClass, TEXT("FRotator specifier actor class should compile")));
		if (ScriptClass == nullptr)
		{
			return;
		}

		const FProperty* EditableRotation = ScriptClass->FindPropertyByName(FName(TEXT("EditableRotation")));
		ASSERT_THAT(IsNotNull(EditableRotation, TEXT("Editable FRotator property should be reflected")));
		if (EditableRotation == nullptr)
		{
			return;
		}

		const FStructProperty* EditableStruct = CastField<const FStructProperty>(EditableRotation);
		ASSERT_THAT(IsNotNull(EditableStruct, TEXT("Editable FRotator should reflect as FStructProperty")));
		if (EditableStruct == nullptr)
		{
			return;
		}
		ASSERT_THAT(AreEqual(TBaseStructure<FRotator>::Get(), EditableStruct->Struct.Get(), TEXT("Editable FRotator should use the native FRotator struct")));
		ASSERT_THAT(IsTrue(EditableRotation->HasAnyPropertyFlags(CPF_Edit), TEXT("EditAnywhere FRotator should set CPF_Edit")));
		ASSERT_THAT(IsTrue(EditableRotation->HasAnyPropertyFlags(CPF_BlueprintVisible), TEXT("BlueprintReadOnly FRotator should set CPF_BlueprintVisible")));
		ASSERT_THAT(IsTrue(EditableRotation->HasAnyPropertyFlags(CPF_BlueprintReadOnly), TEXT("BlueprintReadOnly FRotator should set CPF_BlueprintReadOnly")));
		ASSERT_THAT(AreEqual(FString(TEXT("Coverage|Rotator")), EditableRotation->GetMetaData(TEXT("Category")), TEXT("FRotator Category metadata should round-trip")));
		ASSERT_THAT(AreEqual(FString(TEXT("-180.0")), EditableRotation->GetMetaData(TEXT("ClampMin")), TEXT("FRotator ClampMin metadata should round-trip")));
		ASSERT_THAT(AreEqual(FString(TEXT("180.0")), EditableRotation->GetMetaData(TEXT("ClampMax")), TEXT("FRotator ClampMax metadata should round-trip")));

		const FProperty* ArrayPropertyRaw = ScriptClass->FindPropertyByName(FName(TEXT("ReflectedRotators")));
		ASSERT_THAT(IsNotNull(ArrayPropertyRaw, TEXT("TArray<FRotator> property should be reflected")));
		if (ArrayPropertyRaw == nullptr)
		{
			return;
		}
		const FArrayProperty* ArrayProperty = CastField<const FArrayProperty>(ArrayPropertyRaw);
		ASSERT_THAT(IsNotNull(ArrayProperty, TEXT("ReflectedRotators should be an FArrayProperty")));
		if (ArrayProperty == nullptr)
		{
			return;
		}
		const FStructProperty* ArrayElementProperty = CastField<const FStructProperty>(ArrayProperty->Inner);
		ASSERT_THAT(IsNotNull(ArrayElementProperty, TEXT("TArray<FRotator> element should reflect as FStructProperty")));
		if (ArrayElementProperty == nullptr)
		{
			return;
		}
		ASSERT_THAT(AreEqual(TBaseStructure<FRotator>::Get(), ArrayElementProperty->Struct.Get(), TEXT("TArray<FRotator> element should use the native FRotator struct")));

		const FProperty* MapPropertyRaw = ScriptClass->FindPropertyByName(FName(TEXT("ReflectedRotatorMap")));
		ASSERT_THAT(IsNotNull(MapPropertyRaw, TEXT("TMap<int, FRotator> property should be reflected")));
		if (MapPropertyRaw == nullptr)
		{
			return;
		}
		const FMapProperty* MapProperty = CastField<const FMapProperty>(MapPropertyRaw);
		ASSERT_THAT(IsNotNull(MapProperty, TEXT("ReflectedRotatorMap should be an FMapProperty")));
		if (MapProperty == nullptr)
		{
			return;
		}
		const FStructProperty* MapValueProperty = CastField<const FStructProperty>(MapProperty->ValueProp);
		ASSERT_THAT(IsNotNull(MapValueProperty, TEXT("TMap<int, FRotator> value should reflect as FStructProperty")));
		if (MapValueProperty == nullptr)
		{
			return;
		}
		ASSERT_THAT(AreEqual(TBaseStructure<FRotator>::Get(), MapValueProperty->Struct.Get(), TEXT("TMap<int, FRotator> value should use the native FRotator struct")));

		FActorTestSpawner Spawner;
		Spawner.InitializeGameSubsystems();
		if (!ScriptClass) return;
		ASSERT_THAT(IsTrue(ScriptClass->IsChildOf(AActor::StaticClass())));
		AActor* Actor = &Spawner.SpawnActorAt<AActor>(FVector::ZeroVector, FRotator::ZeroRotator, FActorSpawnParameters(), ScriptClass);
		ASSERT_THAT(IsNotNull(Actor, TEXT("FRotator specifier actor should spawn")));
		if (Actor == nullptr)
		{
			return;
		}
		ASSERT_THAT(IsTrue(BeginRotatorPropertyPlay(Runtime, *Actor)));

		ASSERT_THAT(IsTrue(VerifyByPath<FDoubleProperty, double>(*TestRunner, Actor, TEXT("EditableRotation.Pitch"), 10.0, TEXT("Editable FRotator Pitch should read back"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FDoubleProperty, double>(*TestRunner, Actor, TEXT("EditableRotation.Yaw"), -20.0, TEXT("Editable FRotator Yaw should read back"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FDoubleProperty, double>(*TestRunner, Actor, TEXT("EditableRotation.Roll"), 30.0, TEXT("Editable FRotator Roll should read back"))));

		int32 ArrayCount = 0;
		ASSERT_THAT(IsTrue(GetArrayNumByPath(*TestRunner, Actor, TEXT("ReflectedRotators"), ArrayCount)));
		ASSERT_THAT(AreEqual(2, ArrayCount, TEXT("TArray<FRotator> reflected property should contain BeginPlay values")));
		ASSERT_THAT(IsTrue(VerifyByPath<FDoubleProperty, double>(*TestRunner, Actor, TEXT("ReflectedRotators[0].Yaw"), -20.0, TEXT("TArray<FRotator> should preserve first value"))));

		int32 MapCount = 0;
		ASSERT_THAT(IsTrue(CountNativeMapAtPath(*TestRunner, Actor, TEXT("ReflectedRotatorMap"), MapCount)));
		ASSERT_THAT(AreEqual(1, MapCount, TEXT("TMap<int, FRotator> reflected property should contain BeginPlay value")));

		FRotator MapValue = FRotator::ZeroRotator;
		ASSERT_THAT(IsTrue(ReadIntStructMapValueAtPath(*TestRunner, Actor, TEXT("ReflectedRotatorMap"), 7, MapValue)));
		ASSERT_THAT(IsNear(90.0, MapValue.Roll, 0.001, TEXT("TMap<int, FRotator> should preserve mapped value")));
	}
};

#endif
