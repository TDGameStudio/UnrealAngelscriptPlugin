#include "BindTestHarness.h"
#include "Game/HeadlessGameWorld.h"
#include "Bindings/RuntimePreprocessorTestUtils.h"
#include "Bindings/RuntimeBoundValueTestInvokers.h"
#include "UObject/StructOnScope.h"
#include "UObject/PropertyOptional.h"
#include "Bindings/RuntimeStructMemberTestAccess.h"
#include "Bindings/RuntimeTestPropertyPaths.h"
#include "GameFramework/Actor.h"

#if WITH_ANGELSCRIPT_TESTS

using namespace AngelscriptPreprocessorTestUtils;
using namespace AngelscriptStructMemberAccess;
using namespace AngelscriptTestPropertyPaths;

struct FBindFixture_RuntimeUStructMapOptionalCallsCoverageTests_UStructMapOptionalCallsCoverage_0 : ::AngelscriptBindTest::FBindTestFixtureBase
{
	using UStructMapOptionalCallsCoverage = FBindFixture_RuntimeUStructMapOptionalCallsCoverageTests_UStructMapOptionalCallsCoverage_0;

	static UClass* CompileStructMapOptionalCallsActorClass(FRuntimeLiteralFixture& Runtime, const TCHAR* File, const FString& Source, const TCHAR* Name)
	{
		FCompileObservation Observation;
		const FName ModuleName(*FPaths::GetBaseFilename(File));
		return Runtime.Compile(ModuleName, File, Source, Observation) ? Runtime.CompiledOwner->FindScriptClass(Name) : nullptr;
	}


	static bool FailTest(FAutomationTestBase& Test, const FString& Message)
	{
		FNoDiscardAsserter LocalAssert(Test);
		return LocalAssert.IsTrue(false, *Message);
	}

	template <typename PointerType>
	static bool ExpectNotNull(FAutomationTestBase& Test, const TCHAR* Message, PointerType* Value)
	{
		FNoDiscardAsserter LocalAssert(Test);
		return LocalAssert.IsNotNull(Value, Message);
	}

inline bool GetMapNumByPath(FAutomationTestBase& Test, UObject* Object, FStringView Path, int32& OutCount)
{
	FPropertyBindingPathIndirection Leaf;
	if (!ResolvePathOnObject(Test, Object, Path, Leaf))
	{
		return false;
	}

	const FMapProperty* MapProp = CastField<const FMapProperty>(Leaf.GetProperty());
	if (!Test.TestNotNull(
			*FString::Printf(TEXT("Property '%.*s' should be a TMap"), Path.Len(), Path.GetData()),
			MapProp))
	{
		return false;
	}

	FScriptMapHelper Helper(MapProp, Leaf.GetPropertyAddress());
	OutCount = Helper.Num();
	return true;
}

inline bool GetSetNumByPath(FAutomationTestBase& Test, UObject* Object, FStringView Path, int32& OutCount)
{
	FPropertyBindingPathIndirection Leaf;
	if (!ResolvePathOnObject(Test, Object, Path, Leaf))
	{
		return false;
	}

	const FSetProperty* SetProp = CastField<const FSetProperty>(Leaf.GetProperty());
	if (!Test.TestNotNull(
			*FString::Printf(TEXT("Property '%.*s' should be a TSet"), Path.Len(), Path.GetData()),
			SetProp))
	{
		return false;
	}

	FScriptSetHelper Helper(SetProp, Leaf.GetPropertyAddress());
	OutCount = Helper.Num();
	return true;
}
	using FFunctionInvoker = AngelscriptBoundValueTest::FBoundValueUFunctionInvoker;


	template <typename PointerType>
	static bool ExpectNotNull(FAutomationTestBase& Test, const TCHAR* Message, const TObjectPtr<PointerType>& Value)
	{
		return ExpectNotNull(Test, Message, Value.Get());
	}

	static bool ExpectTrue(FAutomationTestBase& Test, const TCHAR* Message, bool bValue)
	{
		FNoDiscardAsserter LocalAssert(Test);
		return LocalAssert.IsTrue(bValue, Message);
	}

	template <typename ExpectedType, typename ActualType>
	static bool ExpectEqual(FAutomationTestBase& Test, const TCHAR* Message, const ActualType& Actual, const ExpectedType& Expected)
	{
		FNoDiscardAsserter LocalAssert(Test);
		return LocalAssert.AreEqual(Expected, Actual, Message);
	}

	static void SetStructItemFields(
		const FIntProperty& IDProperty,
		const FNameProperty& TagProperty,
		void* ItemAddress,
		int32 ID,
		FName Tag)
	{
		IDProperty.SetPropertyValue_InContainer(ItemAddress, ID);
		TagProperty.SetPropertyValue_InContainer(ItemAddress, Tag);
	}

	static bool AddStructItemToArray(
		FAutomationTestBase& Test,
		const FArrayProperty& ArrayProperty,
		void* ArrayAddress,
		const FIntProperty& IDProperty,
		const FNameProperty& TagProperty,
		int32 ID,
		FName Tag)
	{
		FScriptArrayHelper Helper(&ArrayProperty, ArrayAddress);
		const int32 Index = Helper.AddValue();
		void* ItemAddress = Helper.GetRawPtr(Index);
		if (!ExpectNotNull(Test, TEXT("TArray<FStruct> item should expose writable memory"), ItemAddress))
		{
			return false;
		}

		SetStructItemFields(IDProperty, TagProperty, ItemAddress, ID, Tag);
		return true;
	}

	static bool AddStructItemToMap(
		FAutomationTestBase& Test,
		const FMapProperty& MapProperty,
		void* MapAddress,
		const FIntProperty& IDProperty,
		const FNameProperty& TagProperty,
		int32 Key,
		int32 ID,
		FName Tag)
	{
		const FStructProperty* ValueProperty = CastField<const FStructProperty>(MapProperty.ValueProp);
		if (!ExpectNotNull(Test, TEXT("TMap<int,FStruct> value should be a struct property"), ValueProperty))
		{
			return false;
		}
		if (!ExpectNotNull(Test, TEXT("TMap<int,FStruct> value struct type should be available"), ValueProperty->Struct))
		{
			return false;
		}

		FStructOnScope ValueScope(ValueProperty->Struct);
		void* ValueStorage = ValueScope.GetStructMemory();
		if (!ExpectNotNull(Test, TEXT("TMap<int,FStruct> temporary value should allocate struct memory"), ValueStorage))
		{
			return false;
		}

		SetStructItemFields(IDProperty, TagProperty, ValueStorage, ID, Tag);

		FScriptMapHelper Helper(&MapProperty, MapAddress);
		Helper.AddPair(&Key, ValueStorage);
		return true;
	}

	static bool AddStructKeyToIntMap(
		FAutomationTestBase& Test,
		const FMapProperty& MapProperty,
		void* MapAddress,
		const FIntProperty& IDProperty,
		const FNameProperty& TagProperty,
		int32 ID,
		FName Tag,
		int32 Value)
	{
		const FStructProperty* KeyProperty = CastField<const FStructProperty>(MapProperty.KeyProp);
		if (!ExpectNotNull(Test, TEXT("TMap<FStruct,int> key should be a struct property"), KeyProperty))
		{
			return false;
		}
		if (!ExpectNotNull(Test, TEXT("TMap<FStruct,int> key struct type should be available"), KeyProperty->Struct))
		{
			return false;
		}

		const FIntProperty* ValueProperty = CastField<const FIntProperty>(MapProperty.ValueProp);
		if (!ExpectNotNull(Test, TEXT("TMap<FStruct,int> value should be an int property"), ValueProperty))
		{
			return false;
		}

		FStructOnScope KeyScope(KeyProperty->Struct);
		void* KeyStorage = KeyScope.GetStructMemory();
		if (!ExpectNotNull(Test, TEXT("TMap<FStruct,int> temporary key should allocate struct memory"), KeyStorage))
		{
			return false;
		}

		SetStructItemFields(IDProperty, TagProperty, KeyStorage, ID, Tag);
		FScriptMapHelper Helper(&MapProperty, MapAddress);
		Helper.AddPair(KeyStorage, &Value);
		return true;
	}

	static bool AddStructItemToSet(
		FAutomationTestBase& Test,
		const FSetProperty& SetProperty,
		void* SetAddress,
		const FIntProperty& IDProperty,
		const FNameProperty& TagProperty,
		int32 ID,
		FName Tag)
	{
		FScriptSetHelper Helper(&SetProperty, SetAddress);
		const int32 Index = Helper.AddDefaultValue_Invalid_NeedsRehash();
		if (!ExpectTrue(Test, TEXT("TSet<FStruct> added element index should be valid"), Helper.IsValidIndex(Index)))
		{
			return false;
		}
		void* ItemAddress = Helper.GetElementPtr(Index);
		if (!ExpectNotNull(Test, TEXT("TSet<FStruct> item should expose writable memory"), ItemAddress))
		{
			return false;
		}

		SetStructItemFields(IDProperty, TagProperty, ItemAddress, ID, Tag);
		Helper.Rehash();
		return true;
	}

	static bool GetArrayStructItem(
		FAutomationTestBase& Test,
		const FArrayProperty& ArrayProperty,
		const void* ArrayAddress,
		int32 Index,
		const void*& OutItemAddress)
	{
		FScriptArrayHelper Helper(&ArrayProperty, ArrayAddress);
		if (!ExpectTrue(Test, TEXT("TArray<FStruct> index should be valid"), Helper.IsValidIndex(Index)))
		{
			return false;
		}

		OutItemAddress = Helper.GetRawPtr(Index);
		return ExpectNotNull(Test, TEXT("TArray<FStruct> item should expose readable memory"), OutItemAddress);
	}

	static bool ExpectStructItemFields(
		FAutomationTestBase& Test,
		const FIntProperty& IDProperty,
		const FNameProperty& TagProperty,
		const void* ItemAddress,
		int32 ExpectedID,
		FName ExpectedTag,
		const TCHAR* ContextLabel)
	{
		bool bPassed = true;
		bPassed &= ExpectEqual(Test,
			*FString::Printf(TEXT("%s should preserve ID"), ContextLabel),
			IDProperty.GetPropertyValue_InContainer(ItemAddress),
			ExpectedID);
		bPassed &= ExpectEqual(Test,
			*FString::Printf(TEXT("%s should preserve Tag"), ContextLabel),
			TagProperty.GetPropertyValue_InContainer(ItemAddress),
			ExpectedTag);
		return bPassed;
	}

	static bool GetMapStructValue(
		FAutomationTestBase& Test,
		const FMapProperty& MapProperty,
		const void* MapAddress,
		int32 Key,
		const FStructProperty*& OutStructProperty,
		const void*& OutValueAddress)
	{
		const FIntProperty* KeyProperty = CastField<const FIntProperty>(MapProperty.KeyProp);
		if (!ExpectNotNull(Test, TEXT("TMap<int,FStruct> key should reflect as FIntProperty"), KeyProperty))
		{
			return false;
		}

		OutStructProperty = CastField<const FStructProperty>(MapProperty.ValueProp);
		if (!ExpectNotNull(Test, TEXT("TMap<int,FStruct> value should reflect as FStructProperty"), OutStructProperty))
		{
			return false;
		}

		FScriptMapHelper Helper(&MapProperty, MapAddress);
		for (int32 SparseIndex = 0; SparseIndex < Helper.GetMaxIndex(); ++SparseIndex)
		{
			if (!Helper.IsValidIndex(SparseIndex))
			{
				continue;
			}

			const int32 ActualKey = KeyProperty->GetPropertyValue(Helper.GetKeyPtr(SparseIndex));
			if (ActualKey == Key)
			{
				OutValueAddress = Helper.GetValuePtr(SparseIndex);
				return true;
			}
		}

		FailTest(Test, FString::Printf(TEXT("TMap<int,FStruct> should contain key %d"), Key));
		return false;
	}

	static bool GetIntMapValueByStructKey(
		FAutomationTestBase& Test,
		const FMapProperty& MapProperty,
		const void* MapAddress,
		const FIntProperty& IDProperty,
		const FNameProperty& TagProperty,
		int32 ID,
		FName Tag,
		int32& OutValue)
	{
		const FStructProperty* KeyProperty = CastField<const FStructProperty>(MapProperty.KeyProp);
		if (!ExpectNotNull(Test, TEXT("TMap<FStruct,int> key should reflect as FStructProperty"), KeyProperty))
		{
			return false;
		}
		if (!ExpectNotNull(Test, TEXT("TMap<FStruct,int> key struct type should be available"), KeyProperty->Struct))
		{
			return false;
		}

		const FIntProperty* ValueProperty = CastField<const FIntProperty>(MapProperty.ValueProp);
		if (!ExpectNotNull(Test, TEXT("TMap<FStruct,int> value should reflect as FIntProperty"), ValueProperty))
		{
			return false;
		}

		FStructOnScope KeyScope(KeyProperty->Struct);
		void* KeyStorage = KeyScope.GetStructMemory();
		if (!ExpectNotNull(Test, TEXT("TMap<FStruct,int> lookup key should allocate struct memory"), KeyStorage))
		{
			return false;
		}
		SetStructItemFields(IDProperty, TagProperty, KeyStorage, ID, Tag);

		FScriptMapHelper Helper(&MapProperty, MapAddress);
		for (int32 SparseIndex = 0; SparseIndex < Helper.GetMaxIndex(); ++SparseIndex)
		{
			if (!Helper.IsValidIndex(SparseIndex))
			{
				continue;
			}

			if (KeyProperty->Identical(Helper.GetKeyPtr(SparseIndex), KeyStorage, PPF_None))
			{
				OutValue = ValueProperty->GetPropertyValue(Helper.GetValuePtr(SparseIndex));
				return true;
			}
		}

		FailTest(Test, FString::Printf(TEXT("TMap<FStruct,int> should contain key (%d, %s)"), ID, *Tag.ToString()));
		return false;
	}

	static bool SetContainsStructItem(
		const FSetProperty& SetProperty,
		const void* SetAddress,
		const FIntProperty& IDProperty,
		const FNameProperty& TagProperty,
		int32 ID,
		FName Tag)
	{
		FScriptSetHelper Helper(&SetProperty, SetAddress);
		for (int32 SparseIndex = 0; SparseIndex < Helper.GetMaxIndex(); ++SparseIndex)
		{
			if (!Helper.IsValidIndex(SparseIndex))
			{
				continue;
			}

			const void* ItemAddress = Helper.GetElementPtr(SparseIndex);
			if (IDProperty.GetPropertyValue_InContainer(ItemAddress) == ID
				&& TagProperty.GetPropertyValue_InContainer(ItemAddress) == Tag)
			{
				return true;
			}
		}

		return false;
	}

	static void SetStructScoreLabelFields(
		const FIntProperty& ScoreProperty,
		const FStrProperty& LabelProperty,
		void* ItemAddress,
		int32 Score,
		const FString& Label)
	{
		ScoreProperty.SetPropertyValue_InContainer(ItemAddress, Score);
		LabelProperty.SetPropertyValue_InContainer(ItemAddress, Label);
	}

	static bool AddStructKeyStructValueToMap(
		FAutomationTestBase& Test,
		const FMapProperty& MapProperty,
		void* MapAddress,
		const FIntProperty& KeyIDProperty,
		const FNameProperty& KeyTagProperty,
		int32 KeyID,
		FName KeyTag,
		const FIntProperty& ValueScoreProperty,
		const FStrProperty& ValueLabelProperty,
		int32 ValueScore,
		const FString& ValueLabel)
	{
		const FStructProperty* KeyProperty = CastField<const FStructProperty>(MapProperty.KeyProp);
		if (!ExpectNotNull(Test, TEXT("TMap<FStruct,FStruct> key should be a struct property"), KeyProperty))
		{
			return false;
		}
		if (!ExpectNotNull(Test, TEXT("TMap<FStruct,FStruct> key struct type should be available"), KeyProperty->Struct))
		{
			return false;
		}

		const FStructProperty* ValueProperty = CastField<const FStructProperty>(MapProperty.ValueProp);
		if (!ExpectNotNull(Test, TEXT("TMap<FStruct,FStruct> value should be a struct property"), ValueProperty))
		{
			return false;
		}
		if (!ExpectNotNull(Test, TEXT("TMap<FStruct,FStruct> value struct type should be available"), ValueProperty->Struct))
		{
			return false;
		}

		FStructOnScope KeyScope(KeyProperty->Struct);
		void* KeyStorage = KeyScope.GetStructMemory();
		if (!ExpectNotNull(Test, TEXT("TMap<FStruct,FStruct> temporary key should allocate struct memory"), KeyStorage))
		{
			return false;
		}

		FStructOnScope ValueScope(ValueProperty->Struct);
		void* ValueStorage = ValueScope.GetStructMemory();
		if (!ExpectNotNull(Test, TEXT("TMap<FStruct,FStruct> temporary value should allocate struct memory"), ValueStorage))
		{
			return false;
		}

		SetStructItemFields(KeyIDProperty, KeyTagProperty, KeyStorage, KeyID, KeyTag);
		SetStructScoreLabelFields(ValueScoreProperty, ValueLabelProperty, ValueStorage, ValueScore, ValueLabel);

		FScriptMapHelper Helper(&MapProperty, MapAddress);
		Helper.AddPair(KeyStorage, ValueStorage);
		return true;
	}

	static bool ExpectStructScoreLabelFields(
		FAutomationTestBase& Test,
		const FIntProperty& ScoreProperty,
		const FStrProperty& LabelProperty,
		const void* ItemAddress,
		int32 ExpectedScore,
		const FString& ExpectedLabel,
		const TCHAR* ContextLabel)
	{
		bool bPassed = true;
		bPassed &= ExpectEqual(Test,
			*FString::Printf(TEXT("%s should preserve Score"), ContextLabel),
			ScoreProperty.GetPropertyValue_InContainer(ItemAddress),
			ExpectedScore);
		bPassed &= ExpectEqual(Test,
			*FString::Printf(TEXT("%s should preserve Label"), ContextLabel),
			LabelProperty.GetPropertyValue_InContainer(ItemAddress),
			ExpectedLabel);
		return bPassed;
	}

	static bool GetStructMapValueByStructKey(
		FAutomationTestBase& Test,
		const FMapProperty& MapProperty,
		const void* MapAddress,
		const FIntProperty& KeyIDProperty,
		const FNameProperty& KeyTagProperty,
		int32 KeyID,
		FName KeyTag,
		const FStructProperty*& OutValueProperty,
		const void*& OutValueAddress)
	{
		const FStructProperty* KeyProperty = CastField<const FStructProperty>(MapProperty.KeyProp);
		if (!ExpectNotNull(Test, TEXT("TMap<FStruct,FStruct> key should reflect as FStructProperty"), KeyProperty))
		{
			return false;
		}
		if (!ExpectNotNull(Test, TEXT("TMap<FStruct,FStruct> key struct type should be available"), KeyProperty->Struct))
		{
			return false;
		}

		OutValueProperty = CastField<const FStructProperty>(MapProperty.ValueProp);
		if (!ExpectNotNull(Test, TEXT("TMap<FStruct,FStruct> value should reflect as FStructProperty"), OutValueProperty))
		{
			return false;
		}

		FStructOnScope KeyScope(KeyProperty->Struct);
		void* KeyStorage = KeyScope.GetStructMemory();
		if (!ExpectNotNull(Test, TEXT("TMap<FStruct,FStruct> lookup key should allocate struct memory"), KeyStorage))
		{
			return false;
		}
		SetStructItemFields(KeyIDProperty, KeyTagProperty, KeyStorage, KeyID, KeyTag);

		FScriptMapHelper Helper(&MapProperty, MapAddress);
		for (int32 SparseIndex = 0; SparseIndex < Helper.GetMaxIndex(); ++SparseIndex)
		{
			if (!Helper.IsValidIndex(SparseIndex))
			{
				continue;
			}

			if (KeyProperty->Identical(Helper.GetKeyPtr(SparseIndex), KeyStorage, PPF_None))
			{
				OutValueAddress = Helper.GetValuePtr(SparseIndex);
				return true;
			}
		}

		FailTest(Test, FString::Printf(TEXT("TMap<FStruct,FStruct> should contain key (%d, %s)"), KeyID, *KeyTag.ToString()));
		return false;
	}

	void UStructStructToStructMapParameterAndReturnMatrix()
	{
		FRuntimeLiteralFixture Runtime(*TestRunner);
		const FString Source = TEXT(R"AS(
			USTRUCT(BlueprintType)
			struct FStructToStructMapKey
			{
				UPROPERTY()
				int ID = 0;

				UPROPERTY()
				FName Tag;

				bool opEquals(const FStructToStructMapKey& Other) const
				{
					return ID == Other.ID && Tag == Other.Tag;
				}

				uint32 Hash() const
				{
					return uint32(ID * 941) + Tag.GetHash();
				}
			}

			USTRUCT(BlueprintType)
			struct FStructToStructMapValue
			{
				UPROPERTY()
				int Score = 0;

				UPROPERTY()
				FString Label;
			}

			UCLASS()
			class ACoverageStructToStructMapMatrixActor : AActor
			{
				UPROPERTY()
				int StructStructMapValueCount = 0;

				UPROPERTY()
				int StructStructMapInCount = 0;

				UPROPERTY()
				TMap<FStructToStructMapKey, FStructToStructMapValue> StructStructMapInout;

				UPROPERTY()
				bool StructStructMapValuePreserved = false;

				UPROPERTY()
				bool StructStructMapInPreserved = false;

				UPROPERTY()
				bool StructStructMapInoutSawOriginal = false;

				UPROPERTY()
				bool StructStructMapInoutMutated = false;

				UPROPERTY()
				bool StructStructMapReturnPreserved = false;

				FStructToStructMapKey MakeKey(int ID, FName Tag)
				{
					FStructToStructMapKey Key;
					Key.ID = ID;
					Key.Tag = Tag;
					return Key;
				}

				FStructToStructMapValue MakeValue(int Score, FString Label)
				{
					FStructToStructMapValue Value;
					Value.Score = Score;
					Value.Label = Label;
					return Value;
				}

				UFUNCTION(BlueprintCallable)
				int CountStructStructMapValue(TMap<FStructToStructMapKey, FStructToStructMapValue> Items)
				{
					StructStructMapValueCount = Items.Num();
					FStructToStructMapValue Found;
					StructStructMapValuePreserved =
						Items.Find(MakeKey(11, FName("MapValueB")), Found)
						&& Found.Score == 111
						&& Found.Label == "ValueB";
					return StructStructMapValueCount;
				}

				UFUNCTION(BlueprintCallable)
				int CountStructStructMapIn(const TMap<FStructToStructMapKey, FStructToStructMapValue>& Items)
				{
					StructStructMapInCount = Items.Num();
					FStructToStructMapValue Found;
					StructStructMapInPreserved =
						Items.Find(MakeKey(13, FName("MapInB")), Found)
						&& Found.Score == 113
						&& Found.Label == "InB";
					return StructStructMapInCount;
				}

				UFUNCTION(BlueprintCallable)
				void FillStructStructMapOut(TMap<FStructToStructMapKey, FStructToStructMapValue>& Items)
				{
					Items.Add(MakeKey(20, FName("MapOutA")), MakeValue(220, "OutA"));
					Items.Add(MakeKey(21, FName("MapOutB")), MakeValue(221, "OutB"));
				}

				UFUNCTION(BlueprintCallable)
				void MutateStructStructMapInout(TMap<FStructToStructMapKey, FStructToStructMapValue>& Items)
				{
					FStructToStructMapKey Existing = MakeKey(30, FName("MapInoutA"));
					FStructToStructMapValue Found;
					StructStructMapInoutSawOriginal =
						Items.Find(Existing, Found)
						&& Found.Score == 330
						&& Found.Label == "InoutA";

					Items.Remove(Existing);
					Items.Add(Existing, MakeValue(430, "InoutMutated"));
					Items.Add(MakeKey(31, FName("MapInoutB")), MakeValue(431, "InoutAdded"));
					StructStructMapInout = Items;

					FStructToStructMapValue Mutated;
					StructStructMapInoutMutated =
						Items.Find(Existing, Mutated)
						&& Mutated.Score == 430
						&& Mutated.Label == "InoutMutated";
				}

				UFUNCTION(BlueprintCallable)
				TMap<FStructToStructMapKey, FStructToStructMapValue> ReturnStructStructMap()
				{
					TMap<FStructToStructMapKey, FStructToStructMapValue> Items;
					Items.Add(MakeKey(40, FName("MapReturnA")), MakeValue(440, "ReturnA"));
					Items.Add(MakeKey(41, FName("MapReturnB")), MakeValue(441, "ReturnB"));

					FStructToStructMapValue Found;
					StructStructMapReturnPreserved =
						Items.Find(MakeKey(41, FName("MapReturnB")), Found)
						&& Found.Score == 441
						&& Found.Label == "ReturnB";
					return Items;
				}
			}
			)AS");
		UClass* ScriptClass = CompileStructMapOptionalCallsActorClass(Runtime, TEXT("ASCoverageUStructStructToStructMapParameterAndReturnMatrix.as"), Source, TEXT("ACoverageStructToStructMapMatrixActor"));
		ASSERT_THAT(IsNotNull(ScriptClass, TEXT("UStruct struct-to-struct map matrix actor should compile")));
		if (ScriptClass == nullptr)
		{
			return;
		}

		FActorTestSpawner Spawner;
		Spawner.InitializeGameSubsystems();
		ASSERT_THAT(IsTrue(ScriptClass->IsChildOf(AActor::StaticClass())));
		AActor* Actor = &Spawner.SpawnActorAt<AActor>(FVector::ZeroVector, FRotator::ZeroRotator, FActorSpawnParameters(), ScriptClass);
		ASSERT_THAT(IsNotNull(Actor, TEXT("UStruct struct-to-struct map matrix actor should spawn")));
		if (Actor == nullptr)
		{
			return;
		}

		FMapProperty* StructStructMapInoutProperty = FindFProperty<FMapProperty>(ScriptClass, TEXT("StructStructMapInout"));
		ASSERT_THAT(IsNotNull(StructStructMapInoutProperty, TEXT("TMap<FStruct,FStruct> inout storage should reflect")));
		if (StructStructMapInoutProperty == nullptr)
		{
			return;
		}

		FStructProperty* StructMapKeyProperty = CastField<FStructProperty>(StructStructMapInoutProperty->KeyProp);
		FStructProperty* StructMapValueProperty = CastField<FStructProperty>(StructStructMapInoutProperty->ValueProp);
		ASSERT_THAT(IsNotNull(StructMapKeyProperty, TEXT("TMap<FStruct,FStruct> key should expose the AS key struct")));
		ASSERT_THAT(IsNotNull(StructMapValueProperty, TEXT("TMap<FStruct,FStruct> value should expose the AS value struct")));
		if (StructMapKeyProperty == nullptr || StructMapKeyProperty->Struct == nullptr
			|| StructMapValueProperty == nullptr || StructMapValueProperty->Struct == nullptr)
		{
			return;
		}
		ASSERT_THAT(IsTrue(StructMapKeyProperty->Struct != StructMapValueProperty->Struct,
			TEXT("TMap<FStruct,FStruct> should support distinct generated key and value UScriptStructs")));

		FIntProperty* KeyIDProperty = FindFProperty<FIntProperty>(StructMapKeyProperty->Struct, TEXT("ID"));
		FNameProperty* KeyTagProperty = FindFProperty<FNameProperty>(StructMapKeyProperty->Struct, TEXT("Tag"));
		FIntProperty* ValueScoreProperty = FindFProperty<FIntProperty>(StructMapValueProperty->Struct, TEXT("Score"));
		FStrProperty* ValueLabelProperty = FindFProperty<FStrProperty>(StructMapValueProperty->Struct, TEXT("Label"));
		ASSERT_THAT(IsNotNull(KeyIDProperty, TEXT("Struct map key should expose ID")));
		ASSERT_THAT(IsNotNull(KeyTagProperty, TEXT("Struct map key should expose Tag")));
		ASSERT_THAT(IsNotNull(ValueScoreProperty, TEXT("Struct map value should expose Score")));
		ASSERT_THAT(IsNotNull(ValueLabelProperty, TEXT("Struct map value should expose Label")));
		if (KeyIDProperty == nullptr || KeyTagProperty == nullptr
			|| ValueScoreProperty == nullptr || ValueLabelProperty == nullptr)
		{
			return;
		}

		FFunctionInvoker MapValueInvoker(*TestRunner, Actor, TEXT("CountStructStructMapValue"));
		ASSERT_THAT(IsTrue(MapValueInvoker.IsValid(), TEXT("CountStructStructMapValue should be invokable")));
		if (!MapValueInvoker.IsValid())
		{
			return;
		}
		FProperty* ParamProperty = nullptr;
		void* ParamSlot = nullptr;
		ASSERT_THAT(IsTrue(MapValueInvoker.AddParamSlot(ParamProperty, ParamSlot),
			TEXT("CountStructStructMapValue should expose TMap<FStruct,FStruct> parameter slot")));
		FMapProperty* MapProperty = CastField<FMapProperty>(ParamProperty);
		ASSERT_THAT(IsNotNull(MapProperty, TEXT("TMap<FStruct,FStruct> value parameter should reflect as FMapProperty")));
		if (ParamSlot == nullptr || MapProperty == nullptr)
		{
			return;
		}
		ASSERT_THAT(IsTrue(AddStructKeyStructValueToMap(*TestRunner, *MapProperty, ParamSlot,
			*KeyIDProperty, *KeyTagProperty, 10, FName(TEXT("MapValueA")),
			*ValueScoreProperty, *ValueLabelProperty, 110, FString(TEXT("ValueA")))));
		ASSERT_THAT(IsTrue(AddStructKeyStructValueToMap(*TestRunner, *MapProperty, ParamSlot,
			*KeyIDProperty, *KeyTagProperty, 11, FName(TEXT("MapValueB")),
			*ValueScoreProperty, *ValueLabelProperty, 111, FString(TEXT("ValueB")))));
		ASSERT_THAT(AreEqual(2, MapValueInvoker.CallAndReturn<int32>(0),
			TEXT("Reflected TMap<FStruct,FStruct> by-value parameter should count caller-provided entries")));
		ASSERT_THAT(IsTrue(VerifyByPath<FIntProperty, int32>(*TestRunner, Actor, TEXT("StructStructMapValueCount"), 2,
			TEXT("TMap<FStruct,FStruct> by-value call should update script-side count"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("StructStructMapValuePreserved"), true,
			TEXT("TMap<FStruct,FStruct> by-value call should preserve key lookup and value fields"))));

		FFunctionInvoker MapInInvoker(*TestRunner, Actor, TEXT("CountStructStructMapIn"));
		ASSERT_THAT(IsTrue(MapInInvoker.IsValid(), TEXT("CountStructStructMapIn should be invokable")));
		if (!MapInInvoker.IsValid())
		{
			return;
		}
		ASSERT_THAT(IsTrue(MapInInvoker.AddParamSlot(ParamProperty, ParamSlot),
			TEXT("CountStructStructMapIn should expose TMap<FStruct,FStruct> const ref parameter slot")));
		MapProperty = CastField<FMapProperty>(ParamProperty);
		ASSERT_THAT(IsNotNull(MapProperty, TEXT("TMap<FStruct,FStruct> &in parameter should reflect as FMapProperty")));
		if (ParamSlot == nullptr || MapProperty == nullptr)
		{
			return;
		}
		ASSERT_THAT(IsTrue(AddStructKeyStructValueToMap(*TestRunner, *MapProperty, ParamSlot,
			*KeyIDProperty, *KeyTagProperty, 12, FName(TEXT("MapInA")),
			*ValueScoreProperty, *ValueLabelProperty, 112, FString(TEXT("InA")))));
		ASSERT_THAT(IsTrue(AddStructKeyStructValueToMap(*TestRunner, *MapProperty, ParamSlot,
			*KeyIDProperty, *KeyTagProperty, 13, FName(TEXT("MapInB")),
			*ValueScoreProperty, *ValueLabelProperty, 113, FString(TEXT("InB")))));
		ASSERT_THAT(AreEqual(2, MapInInvoker.CallAndReturn<int32>(0),
			TEXT("Reflected TMap<FStruct,FStruct> &in parameter should count caller-provided entries")));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("StructStructMapInPreserved"), true,
			TEXT("TMap<FStruct,FStruct> &in call should preserve key lookup and value fields"))));

		FFunctionInvoker MapOutInvoker(*TestRunner, Actor, TEXT("FillStructStructMapOut"));
		ASSERT_THAT(IsTrue(MapOutInvoker.IsValid(), TEXT("FillStructStructMapOut should be invokable")));
		if (!MapOutInvoker.IsValid())
		{
			return;
		}
		ASSERT_THAT(IsTrue(MapOutInvoker.AddParamSlot(ParamProperty, ParamSlot),
			TEXT("FillStructStructMapOut should expose TMap<FStruct,FStruct> out parameter slot")));
		MapProperty = CastField<FMapProperty>(ParamProperty);
		ASSERT_THAT(IsNotNull(MapProperty, TEXT("TMap<FStruct,FStruct> &out parameter should reflect as FMapProperty")));
		if (ParamSlot == nullptr || MapProperty == nullptr)
		{
			return;
		}
		ASSERT_THAT(IsTrue(MapOutInvoker.Call(), TEXT("FillStructStructMapOut should execute through reflection")));
		FScriptMapHelper MapOutHelper(MapProperty, ParamSlot);
		ASSERT_THAT(AreEqual(2, MapOutHelper.Num(), TEXT("TMap<FStruct,FStruct> &out should write two entries")));
		const FStructProperty* MapValueStructProperty = nullptr;
		const void* MapValueAddress = nullptr;
		ASSERT_THAT(IsTrue(GetStructMapValueByStructKey(*TestRunner, *MapProperty, ParamSlot,
			*KeyIDProperty, *KeyTagProperty, 21, FName(TEXT("MapOutB")),
			MapValueStructProperty, MapValueAddress)));
		if (MapValueStructProperty == nullptr || MapValueAddress == nullptr)
		{
			return;
		}
		ASSERT_THAT(AreEqual(StructMapValueProperty->Struct, MapValueStructProperty->Struct,
			TEXT("TMap<FStruct,FStruct> &out value should use the generated value UScriptStruct")));
		ASSERT_THAT(IsTrue(ExpectStructScoreLabelFields(*TestRunner, *ValueScoreProperty, *ValueLabelProperty, MapValueAddress,
			221, FString(TEXT("OutB")), TEXT("TMap<FStruct,FStruct> &out value"))));

		FFunctionInvoker MapInoutInvoker(*TestRunner, Actor, TEXT("MutateStructStructMapInout"));
		ASSERT_THAT(IsTrue(MapInoutInvoker.IsValid(), TEXT("MutateStructStructMapInout should be invokable")));
		if (!MapInoutInvoker.IsValid())
		{
			return;
		}
		ASSERT_THAT(IsTrue(MapInoutInvoker.AddParamSlot(ParamProperty, ParamSlot),
			TEXT("MutateStructStructMapInout should expose TMap<FStruct,FStruct> inout parameter slot")));
		MapProperty = CastField<FMapProperty>(ParamProperty);
		ASSERT_THAT(IsNotNull(MapProperty, TEXT("TMap<FStruct,FStruct> &inout parameter should reflect as FMapProperty")));
		if (ParamSlot == nullptr || MapProperty == nullptr)
		{
			return;
		}
		ASSERT_THAT(IsTrue(AddStructKeyStructValueToMap(*TestRunner, *MapProperty, ParamSlot,
			*KeyIDProperty, *KeyTagProperty, 30, FName(TEXT("MapInoutA")),
			*ValueScoreProperty, *ValueLabelProperty, 330, FString(TEXT("InoutA")))));
		ASSERT_THAT(IsTrue(MapInoutInvoker.Call(), TEXT("MutateStructStructMapInout should execute through reflection")));
		FScriptMapHelper MapInoutHelper(MapProperty, ParamSlot);
		ASSERT_THAT(AreEqual(2, MapInoutHelper.Num(), TEXT("TMap<FStruct,FStruct> &inout should add one entry")));
		MapValueStructProperty = nullptr;
		MapValueAddress = nullptr;
		ASSERT_THAT(IsTrue(GetStructMapValueByStructKey(*TestRunner, *MapProperty, ParamSlot,
			*KeyIDProperty, *KeyTagProperty, 30, FName(TEXT("MapInoutA")),
			MapValueStructProperty, MapValueAddress)));
		if (MapValueStructProperty == nullptr || MapValueAddress == nullptr)
		{
			return;
		}
		ASSERT_THAT(IsTrue(ExpectStructScoreLabelFields(*TestRunner, *ValueScoreProperty, *ValueLabelProperty, MapValueAddress,
			430, FString(TEXT("InoutMutated")), TEXT("TMap<FStruct,FStruct> &inout mutated value"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("StructStructMapInoutSawOriginal"), true,
			TEXT("TMap<FStruct,FStruct> &inout call should read caller-provided entries before mutation"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("StructStructMapInoutMutated"), true,
			TEXT("TMap<FStruct,FStruct> &inout call should update script-side state"))));

		FFunctionInvoker MapReturnInvoker(*TestRunner, Actor, TEXT("ReturnStructStructMap"));
		ASSERT_THAT(IsTrue(MapReturnInvoker.IsValid(), TEXT("ReturnStructStructMap should be invokable")));
		if (!MapReturnInvoker.IsValid())
		{
			return;
		}
		ASSERT_THAT(IsTrue(MapReturnInvoker.Call(), TEXT("ReturnStructStructMap should execute through reflection")));
		UFunction* ReturnMapFunction = Actor->FindFunction(TEXT("ReturnStructStructMap"));
		ASSERT_THAT(IsNotNull(ReturnMapFunction, TEXT("ReturnStructStructMap should reflect as a UFunction")));
		if (ReturnMapFunction == nullptr)
		{
			return;
		}
		FMapProperty* MapReturnProperty = CastField<FMapProperty>(ReturnMapFunction->GetReturnProperty());
		ASSERT_THAT(IsNotNull(MapReturnProperty, TEXT("TMap<FStruct,FStruct> return should reflect as FMapProperty")));
		if (MapReturnProperty == nullptr)
		{
			return;
		}
		void* ReturnSlot = MapReturnProperty->ContainerPtrToValuePtr<void>(MapReturnInvoker.GetParamsMemory());
		ASSERT_THAT(IsNotNull(ReturnSlot, TEXT("TMap<FStruct,FStruct> return slot should be readable")));
		if (ReturnSlot == nullptr)
		{
			return;
		}
		FScriptMapHelper MapReturnHelper(MapReturnProperty, ReturnSlot);
		ASSERT_THAT(AreEqual(2, MapReturnHelper.Num(), TEXT("TMap<FStruct,FStruct> return should contain two entries")));
		MapValueStructProperty = nullptr;
		MapValueAddress = nullptr;
		ASSERT_THAT(IsTrue(GetStructMapValueByStructKey(*TestRunner, *MapReturnProperty, ReturnSlot,
			*KeyIDProperty, *KeyTagProperty, 41, FName(TEXT("MapReturnB")),
			MapValueStructProperty, MapValueAddress)));
		if (MapValueStructProperty == nullptr || MapValueAddress == nullptr)
		{
			return;
		}
		ASSERT_THAT(IsTrue(ExpectStructScoreLabelFields(*TestRunner, *ValueScoreProperty, *ValueLabelProperty, MapValueAddress,
			441, FString(TEXT("ReturnB")), TEXT("TMap<FStruct,FStruct> return value"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("StructStructMapReturnPreserved"), true,
			TEXT("TMap<FStruct,FStruct> return function should preserve script-side Find behavior"))));
	}

	void UStructOptionalReturnMatrix()
	{
		FRuntimeLiteralFixture Runtime(*TestRunner);
		const FString Source = TEXT(R"AS(
			USTRUCT(BlueprintType)
			struct FOptionalReturnPayload
			{
				UPROPERTY()
				int Count = 0;

				UPROPERTY()
				FString Label;
			}

			UCLASS()
			class ACoverageStructOptionalReturnActor : AActor
			{
				UPROPERTY()
				bool bSetReturnObserved = false;

				UPROPERTY()
				bool bEmptyReturnObserved = false;

				UPROPERTY()
				int LastSetCount = 0;

				UPROPERTY()
				FString LastSetLabel;

				UFUNCTION(BlueprintCallable)
				TOptional<FOptionalReturnPayload> ReturnSetPayload()
				{
					FOptionalReturnPayload Payload;
					Payload.Count = 64;
					Payload.Label = "OptionalReturn";

					TOptional<FOptionalReturnPayload> Result;
					Result.Set(Payload);

					TOptional<FOptionalReturnPayload> Observed = Result;
					bSetReturnObserved = Observed.IsSet();
					LastSetCount = Observed.GetValue().Count;
					LastSetLabel = Observed.GetValue().Label;
					return Result;
				}

				UFUNCTION(BlueprintCallable)
				TOptional<FOptionalReturnPayload> ReturnEmptyPayload()
				{
					TOptional<FOptionalReturnPayload> Result;
					bEmptyReturnObserved = !Result.IsSet();
					return Result;
				}
			}
			)AS");
		UClass* ScriptClass = CompileStructMapOptionalCallsActorClass(Runtime, TEXT("ASCoverageUStructOptionalReturnMatrix.as"), Source, TEXT("ACoverageStructOptionalReturnActor"));
		ASSERT_THAT(IsNotNull(ScriptClass, TEXT("UStruct optional return actor should compile")));
		if (ScriptClass == nullptr)
		{
			return;
		}

		FActorTestSpawner Spawner;
		Spawner.InitializeGameSubsystems();
		ASSERT_THAT(IsTrue(ScriptClass->IsChildOf(AActor::StaticClass())));
		AActor* Actor = &Spawner.SpawnActorAt<AActor>(FVector::ZeroVector, FRotator::ZeroRotator, FActorSpawnParameters(), ScriptClass);
		ASSERT_THAT(IsNotNull(Actor, TEXT("UStruct optional return actor should spawn")));
		if (Actor == nullptr)
		{
			return;
		}

		UFunction* ReturnSetFunction = ScriptClass->FindFunctionByName(TEXT("ReturnSetPayload"));
		UFunction* ReturnEmptyFunction = ScriptClass->FindFunctionByName(TEXT("ReturnEmptyPayload"));
		ASSERT_THAT(IsNotNull(ReturnSetFunction, TEXT("ReturnSetPayload should reflect as a UFunction")));
		ASSERT_THAT(IsNotNull(ReturnEmptyFunction, TEXT("ReturnEmptyPayload should reflect as a UFunction")));
		if (ReturnSetFunction == nullptr || ReturnEmptyFunction == nullptr)
		{
			return;
		}

		FOptionalProperty* SetReturnProperty = CastField<FOptionalProperty>(ReturnSetFunction->GetReturnProperty());
		FOptionalProperty* EmptyReturnProperty = CastField<FOptionalProperty>(ReturnEmptyFunction->GetReturnProperty());
		ASSERT_THAT(IsNotNull(SetReturnProperty, TEXT("TOptional<FStruct> set return should reflect as FOptionalProperty")));
		ASSERT_THAT(IsNotNull(EmptyReturnProperty, TEXT("TOptional<FStruct> empty return should reflect as FOptionalProperty")));
		if (SetReturnProperty == nullptr || EmptyReturnProperty == nullptr)
		{
			return;
		}

		FStructProperty* SetInnerProperty = CastField<FStructProperty>(SetReturnProperty->GetValueProperty());
		FStructProperty* EmptyInnerProperty = CastField<FStructProperty>(EmptyReturnProperty->GetValueProperty());
		ASSERT_THAT(IsNotNull(SetInnerProperty, TEXT("TOptional<FStruct> set return inner should be FStructProperty")));
		ASSERT_THAT(IsNotNull(EmptyInnerProperty, TEXT("TOptional<FStruct> empty return inner should be FStructProperty")));
		if (SetInnerProperty == nullptr || SetInnerProperty->Struct == nullptr
			|| EmptyInnerProperty == nullptr || EmptyInnerProperty->Struct == nullptr)
		{
			return;
		}
		ASSERT_THAT(AreEqual(SetInnerProperty->Struct, EmptyInnerProperty->Struct,
			TEXT("Set and empty TOptional<FStruct> returns should use the same generated AS USTRUCT")));

		FIntProperty* CountProperty = FindFProperty<FIntProperty>(SetInnerProperty->Struct, TEXT("Count"));
		FStrProperty* LabelProperty = FindFProperty<FStrProperty>(SetInnerProperty->Struct, TEXT("Label"));
		ASSERT_THAT(IsNotNull(CountProperty, TEXT("Optional return payload should expose Count")));
		ASSERT_THAT(IsNotNull(LabelProperty, TEXT("Optional return payload should expose Label")));
		if (CountProperty == nullptr || LabelProperty == nullptr)
		{
			return;
		}

		FFunctionInvoker SetReturnInvoker(*TestRunner, Actor, TEXT("ReturnSetPayload"));
		ASSERT_THAT(IsTrue(SetReturnInvoker.IsValid(), TEXT("ReturnSetPayload should be invokable")));
		if (!SetReturnInvoker.IsValid())
		{
			return;
		}
		ASSERT_THAT(IsTrue(SetReturnInvoker.Call(), TEXT("ReturnSetPayload should execute through reflection")));
		void* SetReturnSlot = SetReturnProperty->ContainerPtrToValuePtr<void>(SetReturnInvoker.GetParamsMemory());
		ASSERT_THAT(IsNotNull(SetReturnSlot, TEXT("TOptional<FStruct> set return slot should be readable")));
		if (SetReturnSlot == nullptr)
		{
			return;
		}
		ASSERT_THAT(IsTrue(SetReturnProperty->IsSet(SetReturnSlot), TEXT("TOptional<FStruct> set return should report IsSet=true")));
		const void* InnerValueAddress = SetReturnProperty->GetValuePointerForRead(SetReturnSlot);
		ASSERT_THAT(IsNotNull(InnerValueAddress, TEXT("TOptional<FStruct> set return should expose inner value memory")));
		if (InnerValueAddress == nullptr)
		{
			return;
		}
		ASSERT_THAT(AreEqual(64, CountProperty->GetPropertyValue_InContainer(InnerValueAddress),
			TEXT("TOptional<FStruct> set return should preserve int fields")));
		ASSERT_THAT(AreEqual(FString(TEXT("OptionalReturn")), LabelProperty->GetPropertyValue_InContainer(InnerValueAddress),
			TEXT("TOptional<FStruct> set return should preserve string fields")));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("bSetReturnObserved"), true,
			TEXT("TOptional<FStruct> set return should be observable in AS before returning"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FIntProperty, int32>(*TestRunner, Actor, TEXT("LastSetCount"), 64,
			TEXT("TOptional<FStruct> set return should preserve AS-side Count reads"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FStrProperty, FString>(*TestRunner, Actor, TEXT("LastSetLabel"), FString(TEXT("OptionalReturn")),
			TEXT("TOptional<FStruct> set return should preserve AS-side Label reads"))));

		FFunctionInvoker EmptyReturnInvoker(*TestRunner, Actor, TEXT("ReturnEmptyPayload"));
		ASSERT_THAT(IsTrue(EmptyReturnInvoker.IsValid(), TEXT("ReturnEmptyPayload should be invokable")));
		if (!EmptyReturnInvoker.IsValid())
		{
			return;
		}
		ASSERT_THAT(IsTrue(EmptyReturnInvoker.Call(), TEXT("ReturnEmptyPayload should execute through reflection")));
		void* EmptyReturnSlot = EmptyReturnProperty->ContainerPtrToValuePtr<void>(EmptyReturnInvoker.GetParamsMemory());
		ASSERT_THAT(IsNotNull(EmptyReturnSlot, TEXT("TOptional<FStruct> empty return slot should be readable")));
		if (EmptyReturnSlot == nullptr)
		{
			return;
		}
		ASSERT_THAT(IsFalse(EmptyReturnProperty->IsSet(EmptyReturnSlot), TEXT("TOptional<FStruct> empty return should report IsSet=false")));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("bEmptyReturnObserved"), true,
			TEXT("TOptional<FStruct> empty return should be observable in AS before returning"))));
	}
};

TEST_CASE("AngelscriptBind.Game.UStructMapOptionalCallsCoverage.UStructStructToStructMapParameterAndReturnMatrix", "[Game][UStructMapOptionalCallsCoverage]")
{
	FBindFixture_RuntimeUStructMapOptionalCallsCoverageTests_UStructMapOptionalCallsCoverage_0 FixtureInstance;
	FixtureInstance.UStructStructToStructMapParameterAndReturnMatrix();
}
TEST_CASE("AngelscriptBind.Game.UStructMapOptionalCallsCoverage.UStructOptionalReturnMatrix", "[Game][UStructMapOptionalCallsCoverage]")
{
	FBindFixture_RuntimeUStructMapOptionalCallsCoverageTests_UStructMapOptionalCallsCoverage_0 FixtureInstance;
	FixtureInstance.UStructOptionalReturnMatrix();
}


#endif
