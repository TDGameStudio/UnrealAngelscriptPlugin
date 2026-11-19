#include "CQTest.h"
#include "RuntimeBoundValueTestInvokers.h"
#include "RuntimeTestPropertyPaths.h"
#include "Components/ActorTestSpawner.h"
#include "GameFramework/Actor.h"

#if WITH_EDITOR && WITH_ANGELSCRIPT_TESTS && WITH_DEV_AUTOMATION_TESTS

using namespace AngelscriptBoundValueTest;
using namespace AngelscriptTestPropertyPaths;

namespace
{
	template<typename Property, typename T>
	bool SetByPath(FAutomationTestBase& Test, UObject* Object, const TCHAR* Path, const T& NewValue)
	{
		const FProperty* Field = nullptr;
		const void* Value = nullptr;
		if (!Test.TestTrue(Path, ResolvePropertyPath(Object, Path, Field, Value))) return false;
		const auto* Typed = CastField<Property>(Field);
		if (!Test.TestNotNull(Path, Typed)) return false;
		Typed->SetPropertyValue(const_cast<void*>(Value), NewValue);
		return true;
	}

	bool GetMapNumByPath(FAutomationTestBase& Test, const UObject* Object, const TCHAR* Path, int32& Count)
	{
		const FProperty* Field = nullptr;
		const void* Value = nullptr;
		if (!Test.TestTrue(Path, ResolvePropertyPath(Object, Path, Field, Value))) return false;
		const auto* Map = CastField<FMapProperty>(Field);
		if (!Test.TestNotNull(Path, Map)) return false;
		Count = FScriptMapHelper(Map, Value).Num();
		return true;
	}

	bool GetSetNumByPath(FAutomationTestBase& Test, const UObject* Object, const TCHAR* Path, int32& Count)
	{
		const FProperty* Field = nullptr;
		const void* Value = nullptr;
		if (!Test.TestTrue(Path, ResolvePropertyPath(Object, Path, Field, Value))) return false;
		const auto* Set = CastField<FSetProperty>(Field);
		if (!Test.TestNotNull(Path, Set)) return false;
		Count = FScriptSetHelper(Set, Value).Num();
		return true;
	}

	template<typename T>
	bool SetContainsByPath(FAutomationTestBase& Test, const UObject* Object, const TCHAR* Path, const T& Search)
	{
		const FProperty* Field = nullptr;
		const void* Value = nullptr;
		if (!Test.TestTrue(Path, ResolvePropertyPath(Object, Path, Field, Value))) return false;
		const auto* Set = CastField<FSetProperty>(Field);
		if (!Test.TestNotNull(Path, Set) || !Test.TestNotNull(TEXT("Set element has the original struct type"), FindTypedBoundProperty<T>(Set->ElementProp))) return false;
		return FScriptSetHelper(Set, Value).FindElementIndexFromHash(&Search) != INDEX_NONE;
	}

	bool GetIntVectorMapValue(FAutomationTestBase& Test, const UObject* Object, const TCHAR* Path, int32 Key, FVector& Out)
	{
		const FProperty* Field = nullptr;
		const void* Value = nullptr;
		if (!Test.TestTrue(Path, ResolvePropertyPath(Object, Path, Field, Value))) return false;
		const auto* Map = CastField<FMapProperty>(Field);
		if (!Test.TestNotNull(Path, Map) || !Test.TestNotNull(TEXT("Map key is int"), CastField<FIntProperty>(Map->KeyProp))) return false;
		const auto* ValueType = FindTypedBoundProperty<FVector>(Map->ValueProp);
		if (!Test.TestNotNull(TEXT("Map value has the original FVector struct"), ValueType)) return false;
		const void* Found = FScriptMapHelper(Map, Value).FindValueFromHash(&Key);
		if (!Test.TestNotNull(TEXT("Find the original map key"), Found)) return false;
		ValueType->CopyCompleteValue(&Out, Found);
		return true;
	}
}

TEST_CLASS_WITH_FLAGS(VectorPropertyCoverage, "Angelscript.UnitTest.Runtime",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
{
	static UClass* CompileVectorPropertyClass(FRuntimeLiteralFixture& Runtime, const TCHAR* File, const FString& Source, const TCHAR* Name)
	{
		FCompileObservation Observation;
		const FName ModuleName(*FPaths::GetBaseFilename(File));
		return Runtime.Compile(ModuleName, File, Source, Observation) ? Runtime.CompiledOwner->FindScriptClass(Name) : nullptr;
	}

	static bool BeginVectorPropertyPlay(FRuntimeLiteralFixture& Runtime, AActor& Actor)
	{
		auto* Owner = FAngelscriptEngine::TryGetByScriptEngine(Runtime.CompiledOwner->GetScriptEngine());
		if (!Runtime.Test.TestNotNull(TEXT("Find the Runtime for actor BeginPlay"), Owner)) return false;
		FAngelscriptEngineScope Scope(*Owner, &Actor);
		if (!Actor.HasActorBegunPlay()) Actor.DispatchBeginPlay();
		return Actor.HasActorBegunPlay();
	}

	TEST_METHOD(FVectorDeclarationDefaults)
	{
		FRuntimeLiteralFixture Runtime(*TestRunner);
		const FString Source = TEXT(R"AS(
			UCLASS()
			class ACoverageFVectorDefaultsActor : AActor
			{
				UPROPERTY()
				FVector ZeroVec = FVector::ZeroVector;

				UPROPERTY()
				FVector OneVec = FVector::OneVector;

				UPROPERTY()
				FVector CustomVec = FVector(1, 2, 3);

				UPROPERTY()
				FVector NoDefaultVec;

				UPROPERTY()
				FVector UpVec = FVector::UpVector;
			}
			)AS");
		UClass* ScriptClass = CompileVectorPropertyClass(Runtime, TEXT("ASCoverageFVectorPropertyDefaults.as"), Source, TEXT("ACoverageFVectorDefaultsActor"));
		ASSERT_THAT(IsNotNull(ScriptClass, TEXT("FVector-defaults actor class should compile")));

		FActorTestSpawner Spawner;
		Spawner.InitializeGameSubsystems();
		if (!ScriptClass) return;
		ASSERT_THAT(IsTrue(ScriptClass->IsChildOf(AActor::StaticClass())));
		AActor* Actor = &Spawner.SpawnActorAt<AActor>(FVector::ZeroVector, FRotator::ZeroRotator, FActorSpawnParameters(), ScriptClass);
		ASSERT_THAT(IsNotNull(Actor, TEXT("FVector-defaults actor should spawn")));

		// Zero vector
		VerifyByPath<FDoubleProperty, double>(*TestRunner, Actor, TEXT("ZeroVec.X"), 0.0, TEXT("FVector::ZeroVector.X"));
		VerifyByPath<FDoubleProperty, double>(*TestRunner, Actor, TEXT("ZeroVec.Y"), 0.0, TEXT("FVector::ZeroVector.Y"));
		VerifyByPath<FDoubleProperty, double>(*TestRunner, Actor, TEXT("ZeroVec.Z"), 0.0, TEXT("FVector::ZeroVector.Z"));

		// One vector
		VerifyByPath<FDoubleProperty, double>(*TestRunner, Actor, TEXT("OneVec.X"), 1.0, TEXT("FVector::OneVector.X"));
		VerifyByPath<FDoubleProperty, double>(*TestRunner, Actor, TEXT("OneVec.Y"), 1.0, TEXT("FVector::OneVector.Y"));
		VerifyByPath<FDoubleProperty, double>(*TestRunner, Actor, TEXT("OneVec.Z"), 1.0, TEXT("FVector::OneVector.Z"));

		// Custom vector
		VerifyByPath<FDoubleProperty, double>(*TestRunner, Actor, TEXT("CustomVec.X"), 1.0, TEXT("FVector custom X"));
		VerifyByPath<FDoubleProperty, double>(*TestRunner, Actor, TEXT("CustomVec.Y"), 2.0, TEXT("FVector custom Y"));
		VerifyByPath<FDoubleProperty, double>(*TestRunner, Actor, TEXT("CustomVec.Z"), 3.0, TEXT("FVector custom Z"));

		// No default (should be zero)
		VerifyByPath<FDoubleProperty, double>(*TestRunner, Actor, TEXT("NoDefaultVec.X"), 0.0, TEXT("FVector no default X"));

		// Up vector
		VerifyByPath<FDoubleProperty, double>(*TestRunner, Actor, TEXT("UpVec.X"), 0.0, TEXT("FVector::UpVector.X"));
		VerifyByPath<FDoubleProperty, double>(*TestRunner, Actor, TEXT("UpVec.Y"), 0.0, TEXT("FVector::UpVector.Y"));
		VerifyByPath<FDoubleProperty, double>(*TestRunner, Actor, TEXT("UpVec.Z"), 1.0, TEXT("FVector::UpVector.Z"));
	}

	// -------------------------------------------------------------------------
	// FVector write round-trip: SetByPath → read back.
	// -------------------------------------------------------------------------
	TEST_METHOD(FVectorWriteRoundTrip)
	{
		FRuntimeLiteralFixture Runtime(*TestRunner);
		const FString Source = TEXT(R"AS(
			UCLASS()
			class ACoverageFVectorWriteActor : AActor
			{
				UPROPERTY()
				FVector VectorValue;
			}
			)AS");
		UClass* ScriptClass = CompileVectorPropertyClass(Runtime, TEXT("ASCoverageFVectorPropertyWriteRoundTrip.as"), Source, TEXT("ACoverageFVectorWriteActor"));
		ASSERT_THAT(IsNotNull(ScriptClass, TEXT("FVector-write actor class should compile")));

		FActorTestSpawner Spawner;
		Spawner.InitializeGameSubsystems();
		if (!ScriptClass) return;
		ASSERT_THAT(IsTrue(ScriptClass->IsChildOf(AActor::StaticClass())));
		AActor* Actor = &Spawner.SpawnActorAt<AActor>(FVector::ZeroVector, FRotator::ZeroRotator, FActorSpawnParameters(), ScriptClass);
		ASSERT_THAT(IsNotNull(Actor, TEXT("FVector-write actor should spawn")));

		// Write positive values (set components individually)
		ASSERT_THAT(IsTrue(SetByPath<FDoubleProperty, double>(*TestRunner, Actor, TEXT("VectorValue.X"), 10.0)));
		ASSERT_THAT(IsTrue(SetByPath<FDoubleProperty, double>(*TestRunner, Actor, TEXT("VectorValue.Y"), 20.0)));
		ASSERT_THAT(IsTrue(SetByPath<FDoubleProperty, double>(*TestRunner, Actor, TEXT("VectorValue.Z"), 30.0)));
		VerifyByPath<FDoubleProperty, double>(*TestRunner, Actor, TEXT("VectorValue.X"), 10.0, TEXT("FVector write X"));
		VerifyByPath<FDoubleProperty, double>(*TestRunner, Actor, TEXT("VectorValue.Y"), 20.0, TEXT("FVector write Y"));
		VerifyByPath<FDoubleProperty, double>(*TestRunner, Actor, TEXT("VectorValue.Z"), 30.0, TEXT("FVector write Z"));

		// Write negative values
		ASSERT_THAT(IsTrue(SetByPath<FDoubleProperty, double>(*TestRunner, Actor, TEXT("VectorValue.X"), -5.0)));
		ASSERT_THAT(IsTrue(SetByPath<FDoubleProperty, double>(*TestRunner, Actor, TEXT("VectorValue.Y"), -10.0)));
		ASSERT_THAT(IsTrue(SetByPath<FDoubleProperty, double>(*TestRunner, Actor, TEXT("VectorValue.Z"), -15.0)));
		VerifyByPath<FDoubleProperty, double>(*TestRunner, Actor, TEXT("VectorValue.X"), -5.0, TEXT("FVector write negative X"));

		// Write zero
		ASSERT_THAT(IsTrue(SetByPath<FDoubleProperty, double>(*TestRunner, Actor, TEXT("VectorValue.X"), 0.0)));
		ASSERT_THAT(IsTrue(SetByPath<FDoubleProperty, double>(*TestRunner, Actor, TEXT("VectorValue.Y"), 0.0)));
		ASSERT_THAT(IsTrue(SetByPath<FDoubleProperty, double>(*TestRunner, Actor, TEXT("VectorValue.Z"), 0.0)));
		VerifyByPath<FDoubleProperty, double>(*TestRunner, Actor, TEXT("VectorValue.X"), 0.0, TEXT("FVector write zero X"));
	}

	// -------------------------------------------------------------------------
	// FVector containers: TArray.
	// -------------------------------------------------------------------------
	TEST_METHOD(FVectorContainerProperties)
	{
		FRuntimeLiteralFixture Runtime(*TestRunner);
		const FString Source = TEXT(R"AS(
			UCLASS()
			class ACoverageFVectorContainerActor : AActor
			{
				UPROPERTY()
				TArray<FVector> VectorArray;

				UPROPERTY()
				TMap<int, FVector> IntToVectorMap;

				UFUNCTION(BlueprintOverride)
				void BeginPlay()
				{
					VectorArray.Add(FVector(1, 0, 0));
					VectorArray.Add(FVector(0, 1, 0));
					VectorArray.Add(FVector(0, 0, 1));

					IntToVectorMap.Add(1, FVector::ForwardVector);
					IntToVectorMap.Add(2, FVector::RightVector);
					IntToVectorMap.Add(3, FVector::UpVector);
				}
			}
			)AS");
		UClass* ScriptClass = CompileVectorPropertyClass(Runtime, TEXT("ASCoverageFVectorPropertyContainer.as"), Source, TEXT("ACoverageFVectorContainerActor"));
		ASSERT_THAT(IsNotNull(ScriptClass, TEXT("FVector-container actor class should compile")));

		FActorTestSpawner Spawner;
		Spawner.InitializeGameSubsystems();
		if (!ScriptClass) return;
		ASSERT_THAT(IsTrue(ScriptClass->IsChildOf(AActor::StaticClass())));
		AActor* Actor = &Spawner.SpawnActorAt<AActor>(FVector::ZeroVector, FRotator::ZeroRotator, FActorSpawnParameters(), ScriptClass);
		ASSERT_THAT(IsNotNull(Actor, TEXT("FVector-container actor should spawn")));
		ASSERT_THAT(IsTrue(BeginVectorPropertyPlay(Runtime, *Actor)));

		// TArray<FVector>
		{
			int32 Length = 0;
			ASSERT_THAT(IsTrue(GetArrayNumByPath(*TestRunner, Actor, TEXT("VectorArray"), Length)));
			ASSERT_THAT(AreEqual(3, Length, TEXT("TArray<FVector> should have 3 elements")));

			VerifyByPath<FDoubleProperty, double>(*TestRunner, Actor, TEXT("VectorArray[0].X"), 1.0, TEXT("TArray<FVector>[0].X"));
			VerifyByPath<FDoubleProperty, double>(*TestRunner, Actor, TEXT("VectorArray[0].Y"), 0.0, TEXT("TArray<FVector>[0].Y"));
			VerifyByPath<FDoubleProperty, double>(*TestRunner, Actor, TEXT("VectorArray[1].Y"), 1.0, TEXT("TArray<FVector>[1].Y"));
			VerifyByPath<FDoubleProperty, double>(*TestRunner, Actor, TEXT("VectorArray[2].Z"), 1.0, TEXT("TArray<FVector>[2].Z"));
		}

		// TMap<int, FVector>
		{
			int32 Count = 0;
			ASSERT_THAT(IsTrue(GetMapNumByPath(*TestRunner, Actor, TEXT("IntToVectorMap"), Count)));
			ASSERT_THAT(AreEqual(3, Count, TEXT("TMap<int,FVector> should have 3 entries")));

			FVector MapValue = FVector::ZeroVector;
			ASSERT_THAT(IsTrue(GetIntVectorMapValue(*TestRunner, Actor, TEXT("IntToVectorMap"), 1, MapValue)));
			ASSERT_THAT(IsNear(1.0, MapValue.X, 0.001, TEXT("TMap<int,FVector>[1].X (ForwardVector)")));

			ASSERT_THAT(IsTrue(GetIntVectorMapValue(*TestRunner, Actor, TEXT("IntToVectorMap"), 3, MapValue)));
			ASSERT_THAT(IsNear(1.0, MapValue.Z, 0.001, TEXT("TMap<int,FVector>[3].Z (UpVector)")));
		}
	}

	TEST_METHOD(FVectorSpecifierAndSetProperties)
	{
		FRuntimeLiteralFixture Runtime(*TestRunner);
		const FString Source = TEXT(R"AS(
			UCLASS()
			class ACoverageFVectorSpecifierAndSetActor : AActor
			{
				UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Coverage|Vector", meta = (MakeEditWidget, ClampMin = "-100.0", ClampMax = "100.0"))
				FVector EditablePoint = FVector(10, -20, 30);

				UPROPERTY()
				TSet<FVector> VectorSet;

				UFUNCTION(BlueprintOverride)
				void BeginPlay()
				{
					VectorSet.Add(FVector::ForwardVector);
					VectorSet.Add(FVector::RightVector);
					VectorSet.Add(FVector::UpVector);
				}
			}
			)AS");
		UClass* ScriptClass = CompileVectorPropertyClass(Runtime, TEXT("ASCoverageFVectorPropertySpecifierAndSet.as"), Source, TEXT("ACoverageFVectorSpecifierAndSetActor"));
		ASSERT_THAT(IsNotNull(ScriptClass, TEXT("FVector specifier/set actor class should compile")));

		const FProperty* EditablePoint = ScriptClass->FindPropertyByName(FName(TEXT("EditablePoint")));
		ASSERT_THAT(IsNotNull(EditablePoint, TEXT("Editable FVector property should be reflected")));
		if (EditablePoint != nullptr)
		{
			ASSERT_THAT(IsNotNull(CastField<const FStructProperty>(EditablePoint), TEXT("Editable FVector should reflect as FStructProperty")));
			ASSERT_THAT(IsTrue(EditablePoint->HasAnyPropertyFlags(CPF_Edit), TEXT("EditAnywhere FVector should set CPF_Edit")));
			ASSERT_THAT(IsTrue(EditablePoint->HasAnyPropertyFlags(CPF_BlueprintVisible), TEXT("BlueprintReadOnly FVector should set CPF_BlueprintVisible")));
			ASSERT_THAT(IsTrue(EditablePoint->HasAnyPropertyFlags(CPF_BlueprintReadOnly), TEXT("BlueprintReadOnly FVector should set CPF_BlueprintReadOnly")));
			ASSERT_THAT(AreEqual(FString(TEXT("Coverage|Vector")), EditablePoint->GetMetaData(TEXT("Category")), TEXT("FVector Category metadata should round-trip")));
			ASSERT_THAT(AreEqual(FString(TEXT("-100.0")), EditablePoint->GetMetaData(TEXT("ClampMin")), TEXT("FVector ClampMin metadata should round-trip")));
			ASSERT_THAT(AreEqual(FString(TEXT("100.0")), EditablePoint->GetMetaData(TEXT("ClampMax")), TEXT("FVector ClampMax metadata should round-trip")));
			ASSERT_THAT(IsTrue(EditablePoint->HasMetaData(TEXT("MakeEditWidget")), TEXT("FVector MakeEditWidget metadata should be present")));
		}

		const FProperty* VectorSetProperty = ScriptClass->FindPropertyByName(FName(TEXT("VectorSet")));
		ASSERT_THAT(IsNotNull(VectorSetProperty, TEXT("TSet<FVector> property should be reflected")));
		const FSetProperty* SetProperty = CastField<const FSetProperty>(VectorSetProperty);
		ASSERT_THAT(IsNotNull(SetProperty, TEXT("VectorSet should be an FSetProperty")));
		if (SetProperty != nullptr)
		{
			const FStructProperty* ElementProperty = CastField<const FStructProperty>(SetProperty->ElementProp);
			ASSERT_THAT(IsNotNull(ElementProperty, TEXT("TSet<FVector> element should reflect as FStructProperty")));
			if (ElementProperty != nullptr)
			{
				ASSERT_THAT(AreEqual(TBaseStructure<FVector>::Get(), ElementProperty->Struct.Get(), TEXT("TSet<FVector> element should use FVector struct")));
			}
		}

		FActorTestSpawner Spawner;
		Spawner.InitializeGameSubsystems();
		if (!ScriptClass) return;
		ASSERT_THAT(IsTrue(ScriptClass->IsChildOf(AActor::StaticClass())));
		AActor* Actor = &Spawner.SpawnActorAt<AActor>(FVector::ZeroVector, FRotator::ZeroRotator, FActorSpawnParameters(), ScriptClass);
		ASSERT_THAT(IsNotNull(Actor, TEXT("FVector specifier/set actor should spawn")));
		ASSERT_THAT(IsTrue(BeginVectorPropertyPlay(Runtime, *Actor)));

		ASSERT_THAT(IsTrue(VerifyByPath<FDoubleProperty, double>(*TestRunner, Actor, TEXT("EditablePoint.X"), 10.0, TEXT("Editable FVector X should read back"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FDoubleProperty, double>(*TestRunner, Actor, TEXT("EditablePoint.Y"), -20.0, TEXT("Editable FVector Y should read back"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FDoubleProperty, double>(*TestRunner, Actor, TEXT("EditablePoint.Z"), 30.0, TEXT("Editable FVector Z should read back"))));

		int32 SetCount = 0;
		ASSERT_THAT(IsTrue(GetSetNumByPath(*TestRunner, Actor, TEXT("VectorSet"), SetCount)));
		ASSERT_THAT(AreEqual(3, SetCount, TEXT("TSet<FVector> should have 3 entries")));
		ASSERT_THAT(IsTrue(SetContainsByPath<FVector>(*TestRunner, Actor, TEXT("VectorSet"), FVector::ForwardVector), TEXT("TSet<FVector> should contain ForwardVector")));
		ASSERT_THAT(IsTrue(SetContainsByPath<FVector>(*TestRunner, Actor, TEXT("VectorSet"), FVector::RightVector), TEXT("TSet<FVector> should contain RightVector")));
		ASSERT_THAT(IsTrue(SetContainsByPath<FVector>(*TestRunner, Actor, TEXT("VectorSet"), FVector::UpVector), TEXT("TSet<FVector> should contain UpVector")));
	}

	TEST_METHOD(FVectorScriptMemberAndLocalUsage)
	{
		FRuntimeLiteralFixture Runtime(*TestRunner);
		const FString Source = TEXT(R"AS(
			const FVector GlobalForward = FVector::ForwardVector;

			UCLASS()
			class ACoverageFVectorScriptMemberActor : AActor
			{
				FVector RawMember = FVector(4, 5, 6);

				UPROPERTY()
				FVector ReflectedMember = FVector::RightVector;

				UFUNCTION()
				int ReadLocalAndConstVectors()
				{
					FVector DefaultLocal;
					FVector CustomLocal = FVector(1, 2, 3);
					const FVector ConstLocal = FVector::UpVector;

					if (DefaultLocal != FVector::ZeroVector)
						return 1;
					if (CustomLocal != FVector(1, 2, 3))
						return 2;
					if (ConstLocal != FVector(0, 0, 1))
						return 3;
					if (GlobalForward != FVector(1, 0, 0))
						return 4;
					return 0;
				}

				UFUNCTION()
				int ReadRawAndReflectedMembers()
				{
					if (RawMember != FVector(4, 5, 6))
						return 10;
					if (ReflectedMember != FVector::RightVector)
						return 20;
					RawMember = RawMember + FVector(1, 1, 1);
					ReflectedMember = FVector(7, 8, 9);
					if (RawMember != FVector(5, 6, 7))
						return 30;
					if (ReflectedMember != FVector(7, 8, 9))
						return 40;
					return 0;
				}
			}
			)AS");
		UClass* ScriptClass = CompileVectorPropertyClass(Runtime, TEXT("ASCoverageFVectorPropertyScriptMemberAndLocal.as"), Source, TEXT("ACoverageFVectorScriptMemberActor"));
		ASSERT_THAT(IsNotNull(ScriptClass, TEXT("FVector script member/local actor class should compile")));
		if (ScriptClass == nullptr)
		{
			return;
		}

		FActorTestSpawner Spawner;
		Spawner.InitializeGameSubsystems();
		if (!ScriptClass) return;
		ASSERT_THAT(IsTrue(ScriptClass->IsChildOf(AActor::StaticClass())));
		AActor* Actor = &Spawner.SpawnActorAt<AActor>(FVector::ZeroVector, FRotator::ZeroRotator, FActorSpawnParameters(), ScriptClass);
		ASSERT_THAT(IsNotNull(Actor, TEXT("FVector script member/local actor should spawn")));
		if (Actor == nullptr)
		{
			return;
		}

		FBoundValueUFunctionInvoker LocalInvoker(*TestRunner, Actor, TEXT("ReadLocalAndConstVectors"));
		ASSERT_THAT(IsTrue(LocalInvoker.IsValid(), TEXT("ReadLocalAndConstVectors should be invokable")));
		if (!LocalInvoker.IsValid())
		{
			return;
		}
		ASSERT_THAT(AreEqual(0, LocalInvoker.CallAndReturn<int32>(INDEX_NONE), TEXT("local/default/const/global FVector values should read correctly")));

		FBoundValueUFunctionInvoker MemberInvoker(*TestRunner, Actor, TEXT("ReadRawAndReflectedMembers"));
		ASSERT_THAT(IsTrue(MemberInvoker.IsValid(), TEXT("ReadRawAndReflectedMembers should be invokable")));
		if (!MemberInvoker.IsValid())
		{
			return;
		}
		ASSERT_THAT(AreEqual(0, MemberInvoker.CallAndReturn<int32>(INDEX_NONE), TEXT("raw and UPROPERTY FVector members should read/write from AS")));
		ASSERT_THAT(IsTrue(VerifyByPath<FDoubleProperty, double>(*TestRunner, Actor, TEXT("ReflectedMember.X"), 7.0, TEXT("Reflected member X should reflect AS write"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FDoubleProperty, double>(*TestRunner, Actor, TEXT("ReflectedMember.Y"), 8.0, TEXT("Reflected member Y should reflect AS write"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FDoubleProperty, double>(*TestRunner, Actor, TEXT("ReflectedMember.Z"), 9.0, TEXT("Reflected member Z should reflect AS write"))));
	}

	TEST_METHOD(FVectorUFunctionPropertyRoundTrip)
	{
		FRuntimeLiteralFixture Runtime(*TestRunner);
		const FString Source = TEXT(R"AS(
			UCLASS()
			class ACoverageFVectorUFunctionPropertyActor : AActor
			{
				UPROPERTY()
				FVector StoredVector = FVector(1, 2, 3);

				UFUNCTION()
				FVector StoreAndReturn(FVector Input)
				{
					StoredVector = Input + FVector(10, 20, 30);
					return StoredVector;
				}

				UFUNCTION()
				FVector UseDefaultParameter(FVector Input = FVector::UpVector)
				{
					StoredVector = Input;
					return StoredVector + FVector::ForwardVector;
				}

				UFUNCTION()
				FVector CallDefaultParameter()
				{
					return UseDefaultParameter();
				}
			}
			)AS");
		UClass* ScriptClass = CompileVectorPropertyClass(Runtime, TEXT("ASCoverageFVectorPropertyUFunctionRoundTrip.as"), Source, TEXT("ACoverageFVectorUFunctionPropertyActor"));
		ASSERT_THAT(IsNotNull(ScriptClass, TEXT("FVector UFUNCTION property actor class should compile")));
		if (ScriptClass == nullptr)
		{
			return;
		}

		FActorTestSpawner Spawner;
		Spawner.InitializeGameSubsystems();
		if (!ScriptClass) return;
		ASSERT_THAT(IsTrue(ScriptClass->IsChildOf(AActor::StaticClass())));
		AActor* Actor = &Spawner.SpawnActorAt<AActor>(FVector::ZeroVector, FRotator::ZeroRotator, FActorSpawnParameters(), ScriptClass);
		ASSERT_THAT(IsNotNull(Actor, TEXT("FVector UFUNCTION property actor should spawn")));
		if (Actor == nullptr)
		{
			return;
		}

		FBoundValueUFunctionInvoker StoreInvoker(*TestRunner, Actor, TEXT("StoreAndReturn"));
		ASSERT_THAT(IsTrue(StoreInvoker.IsValid(), TEXT("StoreAndReturn should be invokable")));
		if (!StoreInvoker.IsValid())
		{
			return;
		}
		StoreInvoker.AddParam<FVector>(FVector(-1, 1000, -3000));
		const FVector StoredResult = StoreInvoker.CallAndReturn<FVector>(FVector::ZeroVector);
		ASSERT_THAT(AreEqual(FVector(9, 1020, -2970), StoredResult, TEXT("UFUNCTION FVector return should include AS property write")));
		ASSERT_THAT(IsTrue(VerifyByPath<FDoubleProperty, double>(*TestRunner, Actor, TEXT("StoredVector.X"), 9.0, TEXT("StoredVector.X should reflect UFUNCTION write"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FDoubleProperty, double>(*TestRunner, Actor, TEXT("StoredVector.Y"), 1020.0, TEXT("StoredVector.Y should reflect large UFUNCTION write"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FDoubleProperty, double>(*TestRunner, Actor, TEXT("StoredVector.Z"), -2970.0, TEXT("StoredVector.Z should reflect negative UFUNCTION write"))));

		FBoundValueUFunctionInvoker DefaultInvoker(*TestRunner, Actor, TEXT("CallDefaultParameter"));
		ASSERT_THAT(IsTrue(DefaultInvoker.IsValid(), TEXT("CallDefaultParameter should be invokable")));
		if (!DefaultInvoker.IsValid())
		{
			return;
		}
		const FVector DefaultResult = DefaultInvoker.CallAndReturn<FVector>(FVector::ZeroVector);
		ASSERT_THAT(AreEqual(FVector(1, 0, 1), DefaultResult, TEXT("UFUNCTION FVector default parameter should execute")));
		ASSERT_THAT(IsTrue(VerifyByPath<FDoubleProperty, double>(*TestRunner, Actor, TEXT("StoredVector.X"), 0.0, TEXT("StoredVector.X should reflect default parameter write"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FDoubleProperty, double>(*TestRunner, Actor, TEXT("StoredVector.Y"), 0.0, TEXT("StoredVector.Y should reflect default parameter write"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FDoubleProperty, double>(*TestRunner, Actor, TEXT("StoredVector.Z"), 1.0, TEXT("StoredVector.Z should reflect default parameter write"))));
	}
};

#endif
