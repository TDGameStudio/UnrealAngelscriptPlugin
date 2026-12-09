#ifdef _MSC_VER
#pragma warning(disable: 4883)
#endif
#include "BindTestHarness.h"
#include "Game/HeadlessGameWorld.h"
#include "Bindings/RuntimePreprocessorTestUtils.h"
#include "Bindings/RuntimeBoundValueTestInvokers.h"
#include "UObject/StructOnScope.h"
#include "Misc/ScopeExit.h"
#include "UObject/UObjectGlobals.h"
#include "Bindings/RuntimeStructMemberTestAccess.h"
#include "Bindings/RuntimeTestPropertyPaths.h"
#include "GameFramework/Actor.h"

#if WITH_ANGELSCRIPT_TESTS

using namespace AngelscriptPreprocessorTestUtils;
using namespace AngelscriptStructMemberAccess;
using namespace AngelscriptTestPropertyPaths;

struct FBindFixture_RuntimeUStructMapPrimitiveParametersCoverageTests_UStructMapPrimitiveParametersCoverage_0 : ::AngelscriptBindTest::FBindTestFixtureBase
{
	using UStructMapPrimitiveParametersCoverage = FBindFixture_RuntimeUStructMapPrimitiveParametersCoverageTests_UStructMapPrimitiveParametersCoverage_0;

	static UClass* CompileStructMapPrimitiveParametersActorClass(FRuntimeLiteralFixture& Runtime, const TCHAR* File, const FString& Source, const TCHAR* Name)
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

	using FScriptFloatProperty = FDoubleProperty;
	using FScriptFloatValue = double;


	static bool FailTest(FAutomationTestBase& Test, const TCHAR* Message)
	{
		FNoDiscardAsserter LocalAssert(Test);
		return LocalAssert.IsTrue(false, Message);
	}

	template <typename KeyPropertyType, typename KeyValueType>
	static bool AddSimpleKeyStructValueToMap(
		FAutomationTestBase& Test,
		const FMapProperty& MapProperty,
		void* MapAddress,
		const KeyValueType& Key,
		const FIntProperty& ValueScoreProperty,
		const FStrProperty& ValueLabelProperty,
		int32 ValueScore,
		const FString& ValueLabel)
	{
		const KeyPropertyType* KeyProperty = CastField<const KeyPropertyType>(MapProperty.KeyProp);
		if (!ExpectNotNull(Test, TEXT("TMap<Simple,FStruct> key should match expected FProperty type"), KeyProperty))
		{
			return false;
		}

		const FStructProperty* ValueProperty = CastField<const FStructProperty>(MapProperty.ValueProp);
		if (!ExpectNotNull(Test, TEXT("TMap<Simple,FStruct> value should be a struct property"), ValueProperty))
		{
			return false;
		}
		if (!ExpectNotNull(Test, TEXT("TMap<Simple,FStruct> value struct type should be available"), ValueProperty->Struct))
		{
			return false;
		}

		FStructOnScope ValueScope(ValueProperty->Struct);
		void* ValueStorage = ValueScope.GetStructMemory();
		if (!ExpectNotNull(Test, TEXT("TMap<Simple,FStruct> temporary value should allocate struct memory"), ValueStorage))
		{
			return false;
		}

		SetStructScoreLabelFields(ValueScoreProperty, ValueLabelProperty, ValueStorage, ValueScore, ValueLabel);

		FScriptMapHelper Helper(&MapProperty, MapAddress);
		Helper.AddPair(&Key, ValueStorage);
		return true;
	}

	template <typename ValuePropertyType, typename ValueType>
	static bool AddStructKeySimpleValueToMap(
		FAutomationTestBase& Test,
		const FMapProperty& MapProperty,
		void* MapAddress,
		const FIntProperty& KeyIDProperty,
		const FNameProperty& KeyTagProperty,
		int32 KeyID,
		FName KeyTag,
		const ValueType& Value)
	{
		const FStructProperty* KeyProperty = CastField<const FStructProperty>(MapProperty.KeyProp);
		if (!ExpectNotNull(Test, TEXT("TMap<FStruct,Simple> key should be a struct property"), KeyProperty))
		{
			return false;
		}
		if (!ExpectNotNull(Test, TEXT("TMap<FStruct,Simple> key struct type should be available"), KeyProperty->Struct))
		{
			return false;
		}

		const ValuePropertyType* ValueProperty = CastField<const ValuePropertyType>(MapProperty.ValueProp);
		if (!ExpectNotNull(Test, TEXT("TMap<FStruct,Simple> value should match expected FProperty type"), ValueProperty))
		{
			return false;
		}

		FStructOnScope KeyScope(KeyProperty->Struct);
		void* KeyStorage = KeyScope.GetStructMemory();
		if (!ExpectNotNull(Test, TEXT("TMap<FStruct,Simple> temporary key should allocate struct memory"), KeyStorage))
		{
			return false;
		}

		SetStructItemFields(KeyIDProperty, KeyTagProperty, KeyStorage, KeyID, KeyTag);
		void* ValueStorage = FMemory_Alloca(ValueProperty->GetSize());
		ValueProperty->InitializeValue(ValueStorage);
		ON_SCOPE_EXIT
		{
			ValueProperty->DestroyValue(ValueStorage);
		};
		ValueProperty->SetPropertyValue(ValueStorage, Value);

		FScriptMapHelper Helper(&MapProperty, MapAddress);
		Helper.AddPair(KeyStorage, ValueStorage);
		return true;
	}

	static bool AddStructKeyNameValueToMap(
		FAutomationTestBase& Test,
		const FMapProperty& MapProperty,
		void* MapAddress,
		const FIntProperty& KeyIDProperty,
		const FNameProperty& KeyTagProperty,
		int32 KeyID,
		FName KeyTag,
		FName Value)
	{
		const FStructProperty* KeyProperty = CastField<const FStructProperty>(MapProperty.KeyProp);
		if (!ExpectNotNull(Test, TEXT("TMap<FStruct,FName> key should be a struct property"), KeyProperty))
		{
			return false;
		}
		if (!ExpectNotNull(Test, TEXT("TMap<FStruct,FName> key struct type should be available"), KeyProperty->Struct))
		{
			return false;
		}

		const FNameProperty* ValueProperty = CastField<const FNameProperty>(MapProperty.ValueProp);
		if (!ExpectNotNull(Test, TEXT("TMap<FStruct,FName> value should be a name property"), ValueProperty))
		{
			return false;
		}

		FStructOnScope KeyScope(KeyProperty->Struct);
		void* KeyStorage = KeyScope.GetStructMemory();
		if (!ExpectNotNull(Test, TEXT("TMap<FStruct,FName> temporary key should allocate struct memory"), KeyStorage))
		{
			return false;
		}

		SetStructItemFields(KeyIDProperty, KeyTagProperty, KeyStorage, KeyID, KeyTag);
		void* ValueStorage = FMemory_Alloca(ValueProperty->GetSize());
		ValueProperty->InitializeValue(ValueStorage);
		ON_SCOPE_EXIT
		{
			ValueProperty->DestroyValue(ValueStorage);
		};
		ValueProperty->SetPropertyValue(ValueStorage, Value);

		FScriptMapHelper Helper(&MapProperty, MapAddress);
		Helper.AddPair(KeyStorage, ValueStorage);
		return true;
	}

	static bool AddStructKeyObjectValueToMap(
		FAutomationTestBase& Test,
		const FMapProperty& MapProperty,
		void* MapAddress,
		const FIntProperty& KeyIDProperty,
		const FNameProperty& KeyTagProperty,
		int32 KeyID,
		FName KeyTag,
		UObject* Value)
	{
		const FStructProperty* KeyProperty = CastField<const FStructProperty>(MapProperty.KeyProp);
		if (!ExpectNotNull(Test, TEXT("TMap<FStruct,UObject> key should be a struct property"), KeyProperty))
		{
			return false;
		}
		if (!ExpectNotNull(Test, TEXT("TMap<FStruct,UObject> key struct type should be available"), KeyProperty->Struct))
		{
			return false;
		}

		const FObjectProperty* ValueProperty = CastField<const FObjectProperty>(MapProperty.ValueProp);
		if (!ExpectNotNull(Test, TEXT("TMap<FStruct,UObject> value should be an object property"), ValueProperty))
		{
			return false;
		}

		FStructOnScope KeyScope(KeyProperty->Struct);
		void* KeyStorage = KeyScope.GetStructMemory();
		if (!ExpectNotNull(Test, TEXT("TMap<FStruct,UObject> temporary key should allocate struct memory"), KeyStorage))
		{
			return false;
		}

		SetStructItemFields(KeyIDProperty, KeyTagProperty, KeyStorage, KeyID, KeyTag);
		FScriptMapHelper Helper(&MapProperty, MapAddress);
		Helper.AddPair(KeyStorage, &Value);
		return true;
	}

	static bool AddStructKeyStringValueToMap(
		FAutomationTestBase& Test,
		const FMapProperty& MapProperty,
		void* MapAddress,
		const FIntProperty& KeyIDProperty,
		const FNameProperty& KeyTagProperty,
		int32 KeyID,
		FName KeyTag,
		const FString& Value)
	{
		const FStructProperty* KeyProperty = CastField<const FStructProperty>(MapProperty.KeyProp);
		if (!ExpectNotNull(Test, TEXT("TMap<FStruct,FString> key should be a struct property"), KeyProperty))
		{
			return false;
		}
		if (!ExpectNotNull(Test, TEXT("TMap<FStruct,FString> key struct type should be available"), KeyProperty->Struct))
		{
			return false;
		}

		const FStrProperty* ValueProperty = CastField<const FStrProperty>(MapProperty.ValueProp);
		if (!ExpectNotNull(Test, TEXT("TMap<FStruct,FString> value should be a string property"), ValueProperty))
		{
			return false;
		}

		FStructOnScope KeyScope(KeyProperty->Struct);
		void* KeyStorage = KeyScope.GetStructMemory();
		if (!ExpectNotNull(Test, TEXT("TMap<FStruct,FString> temporary key should allocate struct memory"), KeyStorage))
		{
			return false;
		}

		SetStructItemFields(KeyIDProperty, KeyTagProperty, KeyStorage, KeyID, KeyTag);
		void* ValueStorage = FMemory_Alloca(ValueProperty->GetSize());
		ValueProperty->InitializeValue(ValueStorage);
		ON_SCOPE_EXIT
		{
			ValueProperty->DestroyValue(ValueStorage);
		};
		ValueProperty->SetPropertyValue(ValueStorage, Value);

		FScriptMapHelper Helper(&MapProperty, MapAddress);
		Helper.AddPair(KeyStorage, ValueStorage);
		return true;
	}

	template <typename KeyPropertyType, typename KeyValueType>
	static bool GetSimpleKeyStructMapValue(
		FAutomationTestBase& Test,
		const FMapProperty& MapProperty,
		const void* MapAddress,
		const KeyValueType& Key,
		const FStructProperty*& OutStructProperty,
		const void*& OutValueAddress)
	{
		const KeyPropertyType* KeyProperty = CastField<const KeyPropertyType>(MapProperty.KeyProp);
		if (!ExpectNotNull(Test, TEXT("TMap<Simple,FStruct> key should match expected FProperty type"), KeyProperty))
		{
			return false;
		}

		OutStructProperty = CastField<const FStructProperty>(MapProperty.ValueProp);
		if (!ExpectNotNull(Test, TEXT("TMap<Simple,FStruct> value should reflect as FStructProperty"), OutStructProperty))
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

			const KeyValueType ActualKey = KeyProperty->GetPropertyValue(Helper.GetKeyPtr(SparseIndex));
			if (ActualKey == Key)
			{
				OutValueAddress = Helper.GetValuePtr(SparseIndex);
				return true;
			}
		}

		FailTest(Test, TEXT("TMap<Simple,FStruct> should contain the expected key"));
		return false;
	}

	template <typename ValuePropertyType, typename ValueType>
	static bool GetSimpleMapValueByStructKey(
		FAutomationTestBase& Test,
		const FMapProperty& MapProperty,
		const void* MapAddress,
		const FIntProperty& IDProperty,
		const FNameProperty& TagProperty,
		int32 ID,
		FName Tag,
		ValueType& OutValue)
	{
		const FStructProperty* KeyProperty = CastField<const FStructProperty>(MapProperty.KeyProp);
		if (!ExpectNotNull(Test, TEXT("TMap<FStruct,Simple> key should reflect as FStructProperty"), KeyProperty))
		{
			return false;
		}
		if (!ExpectNotNull(Test, TEXT("TMap<FStruct,Simple> key struct type should be available"), KeyProperty->Struct))
		{
			return false;
		}

		const ValuePropertyType* ValueProperty = CastField<const ValuePropertyType>(MapProperty.ValueProp);
		if (!ExpectNotNull(Test, TEXT("TMap<FStruct,Simple> value should match expected FProperty type"), ValueProperty))
		{
			return false;
		}

		FStructOnScope KeyScope(KeyProperty->Struct);
		void* KeyStorage = KeyScope.GetStructMemory();
		if (!ExpectNotNull(Test, TEXT("TMap<FStruct,Simple> lookup key should allocate struct memory"), KeyStorage))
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

		FailTest(Test, FString::Printf(TEXT("TMap<FStruct,Simple> should contain key (%d, %s)"), ID, *Tag.ToString()));
		return false;
	}

	static bool GetObjectMapValueByStructKey(
		FAutomationTestBase& Test,
		const FMapProperty& MapProperty,
		const void* MapAddress,
		const FIntProperty& IDProperty,
		const FNameProperty& TagProperty,
		int32 ID,
		FName Tag,
		UObject*& OutValue)
	{
		const FStructProperty* KeyProperty = CastField<const FStructProperty>(MapProperty.KeyProp);
		if (!ExpectNotNull(Test, TEXT("TMap<FStruct,UObject> key should reflect as FStructProperty"), KeyProperty))
		{
			return false;
		}
		if (!ExpectNotNull(Test, TEXT("TMap<FStruct,UObject> key struct type should be available"), KeyProperty->Struct))
		{
			return false;
		}

		const FObjectProperty* ValueProperty = CastField<const FObjectProperty>(MapProperty.ValueProp);
		if (!ExpectNotNull(Test, TEXT("TMap<FStruct,UObject> value should reflect as FObjectProperty"), ValueProperty))
		{
			return false;
		}

		FStructOnScope KeyScope(KeyProperty->Struct);
		void* KeyStorage = KeyScope.GetStructMemory();
		if (!ExpectNotNull(Test, TEXT("TMap<FStruct,UObject> lookup key should allocate struct memory"), KeyStorage))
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
				OutValue = ValueProperty->GetObjectPropertyValue(Helper.GetValuePtr(SparseIndex));
				return true;
			}
		}

		FailTest(Test, FString::Printf(TEXT("TMap<FStruct,UObject> should contain key (%d, %s)"), ID, *Tag.ToString()));
		return false;
	}

	static bool AddObjectKeyStructValueToMap(
		FAutomationTestBase& Test,
		const FMapProperty& MapProperty,
		void* MapAddress,
		UObject* Key,
		const FIntProperty& ValueScoreProperty,
		const FStrProperty& ValueLabelProperty,
		int32 ValueScore,
		const FString& ValueLabel)
	{
		const FObjectProperty* KeyProperty = CastField<const FObjectProperty>(MapProperty.KeyProp);
		if (!ExpectNotNull(Test, TEXT("TMap<UObject,FStruct> key should be an object property"), KeyProperty))
		{
			return false;
		}

		const FStructProperty* ValueProperty = CastField<const FStructProperty>(MapProperty.ValueProp);
		if (!ExpectNotNull(Test, TEXT("TMap<UObject,FStruct> value should be a struct property"), ValueProperty))
		{
			return false;
		}
		if (!ExpectNotNull(Test, TEXT("TMap<UObject,FStruct> value struct type should be available"), ValueProperty->Struct))
		{
			return false;
		}

		FStructOnScope ValueScope(ValueProperty->Struct);
		void* ValueStorage = ValueScope.GetStructMemory();
		if (!ExpectNotNull(Test, TEXT("TMap<UObject,FStruct> temporary value should allocate struct memory"), ValueStorage))
		{
			return false;
		}

		SetStructScoreLabelFields(ValueScoreProperty, ValueLabelProperty, ValueStorage, ValueScore, ValueLabel);

		FScriptMapHelper Helper(&MapProperty, MapAddress);
		Helper.AddPair(&Key, ValueStorage);
		return true;
	}

	static bool GetObjectKeyStructMapValue(
		FAutomationTestBase& Test,
		const FMapProperty& MapProperty,
		const void* MapAddress,
		UObject* Key,
		const FStructProperty*& OutStructProperty,
		const void*& OutValueAddress)
	{
		const FObjectProperty* KeyProperty = CastField<const FObjectProperty>(MapProperty.KeyProp);
		if (!ExpectNotNull(Test, TEXT("TMap<UObject,FStruct> key should reflect as FObjectProperty"), KeyProperty))
		{
			return false;
		}

		OutStructProperty = CastField<const FStructProperty>(MapProperty.ValueProp);
		if (!ExpectNotNull(Test, TEXT("TMap<UObject,FStruct> value should reflect as FStructProperty"), OutStructProperty))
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

			if (KeyProperty->GetObjectPropertyValue(Helper.GetKeyPtr(SparseIndex)) == Key)
			{
				OutValueAddress = Helper.GetValuePtr(SparseIndex);
				return true;
			}
		}

		FailTest(Test, TEXT("TMap<UObject,FStruct> should contain the expected key"));
		return false;
	}

	void UStructMapPrimitiveKeyValueParameterAndReturnMatrix()
	{
		FRuntimeLiteralFixture Runtime(*TestRunner);

		const FString ScriptSource =
			FString(TEXT(R"AS(
			USTRUCT(BlueprintType)
			struct FMapPrimitiveKey
			{
				UPROPERTY()
				int ID = 0;

				UPROPERTY()
				FName Tag;

				bool opEquals(const FMapPrimitiveKey& Other) const
				{
					return ID == Other.ID && Tag == Other.Tag;
				}

				uint32 Hash() const
				{
					return uint32(ID * 977) + Tag.GetHash();
				}
			}

			USTRUCT(BlueprintType)
			struct FMapPrimitiveValue
			{
				UPROPERTY()
				int Score = 0;

				UPROPERTY()
				FString Label;
			}
			)AS")) + TEXT("\n") +
			FString(TEXT(R"AS(

			UCLASS()
			class UCoverageStructMapPrimitiveKeyObject : UObject
			{
				UPROPERTY()
				int Value = 0;
			}

			UCLASS()
			class ACoverageStructMapPrimitiveMatrixActor : AActor
			{
				UPROPERTY()
				int BoolStructValueCount = 0;

				UPROPERTY()
				int BoolStructInCount = 0;

				UPROPERTY()
				TMap<bool, FMapPrimitiveValue> BoolStructInout;

				UPROPERTY()
				bool BoolStructValuePreserved = false;

				UPROPERTY()
				bool BoolStructInPreserved = false;

				UPROPERTY()
				bool BoolStructInoutSawOriginal = false;

				UPROPERTY()
				bool BoolStructInoutMutated = false;

				UPROPERTY()
				bool BoolStructReturnPreserved = false;

				UPROPERTY()
				int FloatStructValueCount = 0;

				UPROPERTY()
				int FloatStructInCount = 0;

				UPROPERTY()
				TMap<float, FMapPrimitiveValue> FloatStructInout;

				UPROPERTY()
				bool FloatStructValuePreserved = false;

				UPROPERTY()
				bool FloatStructInPreserved = false;

				UPROPERTY()
				bool FloatStructInoutSawOriginal = false;

				UPROPERTY()
				bool FloatStructInoutMutated = false;

				UPROPERTY()
				bool FloatStructReturnPreserved = false;

				UPROPERTY()
				int ObjectStructValueCount = 0;

				UPROPERTY()
				int ObjectStructInCount = 0;

				UPROPERTY()
				TMap<UCoverageStructMapPrimitiveKeyObject, FMapPrimitiveValue> ObjectStructInout;

				UPROPERTY()
				bool ObjectStructValuePreserved = false;

				UPROPERTY()
				bool ObjectStructInPreserved = false;

				UPROPERTY()
				bool ObjectStructInoutSawOriginal = false;

				UPROPERTY()
				bool ObjectStructInoutMutated = false;

				UPROPERTY()
				bool ObjectStructReturnPreserved = false;

				UPROPERTY()
				int StructBoolValueCount = 0;

				UPROPERTY()
				int StructBoolInCount = 0;

				UPROPERTY()
				TMap<FMapPrimitiveKey, bool> StructBoolInout;

				UPROPERTY()
				bool StructBoolValuePreserved = false;

				UPROPERTY()
				bool StructBoolInPreserved = false;

				UPROPERTY()
				bool StructBoolInoutSawOriginal = false;

				UPROPERTY()
				bool StructBoolInoutMutated = false;

				UPROPERTY()
				bool StructBoolReturnPreserved = false;

				UPROPERTY()
				int StructFloatValueCount = 0;

				UPROPERTY()
				int StructFloatInCount = 0;

				UPROPERTY()
				TMap<FMapPrimitiveKey, float> StructFloatInout;

				UPROPERTY()
				bool StructFloatValuePreserved = false;

				UPROPERTY()
				bool StructFloatInPreserved = false;

				UPROPERTY()
				bool StructFloatInoutSawOriginal = false;

				UPROPERTY()
				bool StructFloatInoutMutated = false;

				UPROPERTY()
				bool StructFloatReturnPreserved = false;

				FMapPrimitiveKey MakeKey(int ID, FName Tag)
				{
					FMapPrimitiveKey Key;
					Key.ID = ID;
					Key.Tag = Tag;
					return Key;
				}

				FMapPrimitiveValue MakeValue(int Score, FString Label)
				{
					FMapPrimitiveValue Value;
					Value.Score = Score;
					Value.Label = Label;
					return Value;
				}

				UCoverageStructMapPrimitiveKeyObject MakeObjectKey(int Value)
				{
					UCoverageStructMapPrimitiveKeyObject Object = Cast<UCoverageStructMapPrimitiveKeyObject>(NewObject(this, UCoverageStructMapPrimitiveKeyObject::StaticClass()));
					Object.Value = Value;
					return Object;
				}

				UFUNCTION(BlueprintCallable)
				int CountBoolStructValue(TMap<bool, FMapPrimitiveValue> Items)
				{
					BoolStructValueCount = Items.Num();
					FMapPrimitiveValue Found;
					BoolStructValuePreserved =
						Items.Find(false, Found)
						&& Found.Score == 102
						&& Found.Label == "BoolValueFalse";
					return BoolStructValueCount;
				}

				UFUNCTION(BlueprintCallable)
				int CountBoolStructIn(const TMap<bool, FMapPrimitiveValue>& Items)
				{
					BoolStructInCount = Items.Num();
					FMapPrimitiveValue Found;
					BoolStructInPreserved =
						Items.Find(true, Found)
						&& Found.Score == 111
						&& Found.Label == "BoolInTrue";
					return BoolStructInCount;
				}

				UFUNCTION(BlueprintCallable)
				void FillBoolStructOut(TMap<bool, FMapPrimitiveValue>& Items)
				{
					Items.Add(true, MakeValue(121, "BoolOutTrue"));
					Items.Add(false, MakeValue(122, "BoolOutFalse"));
				}

				UFUNCTION(BlueprintCallable)
				void MutateBoolStructInout(TMap<bool, FMapPrimitiveValue>& Items)
				{
					FMapPrimitiveValue Found;
					BoolStructInoutSawOriginal =
						Items.Find(true, Found)
						&& Found.Score == 131
						&& Found.Label == "BoolInoutTrue";
					Items.Add(true, MakeValue(231, "BoolInoutMutated"));
					Items.Add(false, MakeValue(232, "BoolInoutAdded"));
					BoolStructInout = Items;

					FMapPrimitiveValue Mutated;
					BoolStructInoutMutated =
						Items.Find(true, Mutated)
						&& Mutated.Score == 231
						&& Mutated.Label == "BoolInoutMutated";
				}

				UFUNCTION(BlueprintCallable)
				TMap<bool, FMapPrimitiveValue> ReturnBoolStruct()
				{
					TMap<bool, FMapPrimitiveValue> Items;
					Items.Add(true, MakeValue(141, "BoolReturnTrue"));
					Items.Add(false, MakeValue(142, "BoolReturnFalse"));

					FMapPrimitiveValue Found;
					BoolStructReturnPreserved =
						Items.Find(false, Found)
						&& Found.Score == 142
						&& Found.Label == "BoolReturnFalse";
					return Items;
				}
				)AS")) + TEXT("\n") +
			FString(TEXT(R"AS(

				UFUNCTION(BlueprintCallable)
				int CountFloatStructValue(TMap<float, FMapPrimitiveValue> Items)
				{
					FloatStructValueCount = Items.Num();
					FMapPrimitiveValue Found;
					FloatStructValuePreserved =
						Items.Find(102.5f, Found)
						&& Found.Score == 102
						&& Found.Label == "FloatValueB";
					return FloatStructValueCount;
				}

				UFUNCTION(BlueprintCallable)
				int CountFloatStructIn(const TMap<float, FMapPrimitiveValue>& Items)
				{
					FloatStructInCount = Items.Num();
					FMapPrimitiveValue Found;
					FloatStructInPreserved =
						Items.Find(112.5f, Found)
						&& Found.Score == 112
						&& Found.Label == "FloatInB";
					return FloatStructInCount;
				}

				UFUNCTION(BlueprintCallable)
				void FillFloatStructOut(TMap<float, FMapPrimitiveValue>& Items)
				{
					Items.Add(121.5f, MakeValue(121, "FloatOutA"));
					Items.Add(122.5f, MakeValue(122, "FloatOutB"));
				}

				UFUNCTION(BlueprintCallable)
				void MutateFloatStructInout(TMap<float, FMapPrimitiveValue>& Items)
				{
					FMapPrimitiveValue Found;
					FloatStructInoutSawOriginal =
						Items.Find(131.5f, Found)
						&& Found.Score == 131
						&& Found.Label == "FloatInoutA";
					Items.Add(131.5f, MakeValue(231, "FloatInoutMutated"));
					Items.Add(132.5f, MakeValue(232, "FloatInoutAdded"));
					FloatStructInout = Items;

					FMapPrimitiveValue Mutated;
					FloatStructInoutMutated =
						Items.Find(131.5f, Mutated)
						&& Mutated.Score == 231
						&& Mutated.Label == "FloatInoutMutated";
				}

				UFUNCTION(BlueprintCallable)
				TMap<float, FMapPrimitiveValue> ReturnFloatStruct()
				{
					TMap<float, FMapPrimitiveValue> Items;
					Items.Add(141.5f, MakeValue(141, "FloatReturnA"));
					Items.Add(142.5f, MakeValue(142, "FloatReturnB"));

					FMapPrimitiveValue Found;
					FloatStructReturnPreserved =
						Items.Find(142.5f, Found)
						&& Found.Score == 142
						&& Found.Label == "FloatReturnB";
					return Items;
				}

				UFUNCTION(BlueprintCallable)
				int CountObjectStructValue(TMap<UCoverageStructMapPrimitiveKeyObject, FMapPrimitiveValue> Items)
				{
					ObjectStructValueCount = Items.Num();
					auto It = Items.Iterator();
					while (It.CanProceed)
					{
						It.Proceed();
						UCoverageStructMapPrimitiveKeyObject Key = It.GetKey();
						FMapPrimitiveValue Value = It.GetValue();
						if (Key != nullptr && Key.Value == 202 && Value.Score == 202 && Value.Label == "ObjectValueB")
						{
							ObjectStructValuePreserved = true;
						}
					}
					return ObjectStructValueCount;
				}

				UFUNCTION(BlueprintCallable)
				int CountObjectStructIn(const TMap<UCoverageStructMapPrimitiveKeyObject, FMapPrimitiveValue>& Items)
				{
					ObjectStructInCount = Items.Num();
					auto It = Items.Iterator();
					while (It.CanProceed)
					{
						It.Proceed();
						UCoverageStructMapPrimitiveKeyObject Key = It.GetKey();
						FMapPrimitiveValue Value = It.GetValue();
						if (Key != nullptr && Key.Value == 212 && Value.Score == 212 && Value.Label == "ObjectInB")
						{
							ObjectStructInPreserved = true;
						}
					}
					return ObjectStructInCount;
				}

				UFUNCTION(BlueprintCallable)
				void FillObjectStructOut(TMap<UCoverageStructMapPrimitiveKeyObject, FMapPrimitiveValue>& Items)
				{
					Items.Add(MakeObjectKey(221), MakeValue(221, "ObjectOutA"));
					Items.Add(MakeObjectKey(222), MakeValue(222, "ObjectOutB"));
				}

				UFUNCTION(BlueprintCallable)
				void MutateObjectStructInout(UPARAM(ref) TMap<UCoverageStructMapPrimitiveKeyObject, FMapPrimitiveValue>& Items)
				{
					{
						auto It = Items.Iterator();
						while (It.CanProceed)
						{
							It.Proceed();
							UCoverageStructMapPrimitiveKeyObject Key = It.GetKey();
							FMapPrimitiveValue Value = It.GetValue();
							if (Key != nullptr && Key.Value == 231 && Value.Score == 231 && Value.Label == "ObjectInoutA")
							{
								ObjectStructInoutSawOriginal = true;
								It.SetValue(MakeValue(331, "ObjectInoutMutated"));
							}
						}
					}
					Items.Add(MakeObjectKey(232), MakeValue(332, "ObjectInoutAdded"));
					ObjectStructInout = Items;

					auto CheckIt = ObjectStructInout.Iterator();
					while (CheckIt.CanProceed)
					{
						CheckIt.Proceed();
						UCoverageStructMapPrimitiveKeyObject Key = CheckIt.GetKey();
						FMapPrimitiveValue Value = CheckIt.GetValue();
						if (Key != nullptr && Key.Value == 231 && Value.Score == 331 && Value.Label == "ObjectInoutMutated")
						{
							ObjectStructInoutMutated = true;
						}
					}
				}

				UFUNCTION(BlueprintCallable)
				TMap<UCoverageStructMapPrimitiveKeyObject, FMapPrimitiveValue> ReturnObjectStruct()
				{
					TMap<UCoverageStructMapPrimitiveKeyObject, FMapPrimitiveValue> Items;
					Items.Add(MakeObjectKey(241), MakeValue(241, "ObjectReturnA"));
					Items.Add(MakeObjectKey(242), MakeValue(242, "ObjectReturnB"));

					auto It = Items.Iterator();
					while (It.CanProceed)
					{
						It.Proceed();
						UCoverageStructMapPrimitiveKeyObject Key = It.GetKey();
						FMapPrimitiveValue Value = It.GetValue();
						if (Key != nullptr && Key.Value == 242 && Value.Score == 242 && Value.Label == "ObjectReturnB")
						{
					ObjectStructReturnPreserved = true;
						}
					}
					return Items;
				}
				)AS")) + TEXT("\n") +
			FString(TEXT(R"AS(

				UFUNCTION(BlueprintCallable)
				int CountStructBoolValue(TMap<FMapPrimitiveKey, bool> Items)
				{
					StructBoolValueCount = Items.Num();
					bool Found = true;
					StructBoolValuePreserved =
						Items.Find(MakeKey(301, FName("ValueFalse")), Found)
						&& !Found;
					return StructBoolValueCount;
				}

				UFUNCTION(BlueprintCallable)
				int CountStructBoolIn(const TMap<FMapPrimitiveKey, bool>& Items)
				{
					StructBoolInCount = Items.Num();
					bool Found = false;
					StructBoolInPreserved =
						Items.Find(MakeKey(310, FName("InTrue")), Found)
						&& Found;
					return StructBoolInCount;
				}

				UFUNCTION(BlueprintCallable)
				void FillStructBoolOut(TMap<FMapPrimitiveKey, bool>& Items)
				{
					Items.Add(MakeKey(320, FName("OutTrue")), true);
					Items.Add(MakeKey(321, FName("OutFalse")), false);
				}

				UFUNCTION(BlueprintCallable)
				void MutateStructBoolInout(TMap<FMapPrimitiveKey, bool>& Items)
				{
					FMapPrimitiveKey Existing = MakeKey(330, FName("InoutTrue"));
					bool Found = false;
					StructBoolInoutSawOriginal =
						Items.Find(Existing, Found)
						&& Found;
					Items.Add(Existing, false);
					Items.Add(MakeKey(331, FName("InoutAdded")), true);
					StructBoolInout = Items;

					bool Mutated = true;
					StructBoolInoutMutated =
						Items.Find(Existing, Mutated)
						&& !Mutated;
				}

				UFUNCTION(BlueprintCallable)
				TMap<FMapPrimitiveKey, bool> ReturnStructBool()
				{
					TMap<FMapPrimitiveKey, bool> Items;
					Items.Add(MakeKey(340, FName("ReturnTrue")), true);
					Items.Add(MakeKey(341, FName("ReturnFalse")), false);

					bool Found = true;
					StructBoolReturnPreserved =
						Items.Find(MakeKey(341, FName("ReturnFalse")), Found)
						&& !Found;
					return Items;
				}
				)AS")) + TEXT("\n") +
			FString(TEXT(R"AS(

				UFUNCTION(BlueprintCallable)
				int CountStructFloatValue(TMap<FMapPrimitiveKey, float> Items)
				{
					StructFloatValueCount = Items.Num();
					float Found = 0.0f;
					StructFloatValuePreserved =
						Items.Find(MakeKey(501, FName("ValueFloatB")), Found)
						&& Found == 502.5f;
					return StructFloatValueCount;
				}

				UFUNCTION(BlueprintCallable)
				int CountStructFloatIn(const TMap<FMapPrimitiveKey, float>& Items)
				{
					StructFloatInCount = Items.Num();
					float Found = 0.0f;
					StructFloatInPreserved =
						Items.Find(MakeKey(511, FName("InFloatB")), Found)
						&& Found == 512.5f;
					return StructFloatInCount;
				}

				UFUNCTION(BlueprintCallable)
				void FillStructFloatOut(TMap<FMapPrimitiveKey, float>& Items)
				{
					Items.Add(MakeKey(520, FName("OutFloatA")), 521.5f);
					Items.Add(MakeKey(521, FName("OutFloatB")), 522.5f);
				}

				UFUNCTION(BlueprintCallable)
				void MutateStructFloatInout(TMap<FMapPrimitiveKey, float>& Items)
				{
					FMapPrimitiveKey Existing = MakeKey(530, FName("InoutFloatA"));
					float Found = 0.0f;
					StructFloatInoutSawOriginal =
						Items.Find(Existing, Found)
						&& Found == 531.5f;
					Items.Add(Existing, 631.5f);
					Items.Add(MakeKey(531, FName("InoutFloatB")), 632.5f);
					StructFloatInout = Items;

					float Mutated = 0.0f;
					StructFloatInoutMutated =
						Items.Find(Existing, Mutated)
						&& Mutated == 631.5f;
				}

				UFUNCTION(BlueprintCallable)
				TMap<FMapPrimitiveKey, float> ReturnStructFloat()
				{
					TMap<FMapPrimitiveKey, float> Items;
					Items.Add(MakeKey(540, FName("ReturnFloatA")), 541.5f);
					Items.Add(MakeKey(541, FName("ReturnFloatB")), 542.5f);

					float Found = 0.0f;
					StructFloatReturnPreserved =
						Items.Find(MakeKey(541, FName("ReturnFloatB")), Found)
						&& Found == 542.5f;
					return Items;
				}
			}
			)AS"));

		UClass* ScriptClass = CompileStructMapPrimitiveParametersActorClass(Runtime, TEXT("ASCoverageUStructMapPrimitiveKeyValueParameterAndReturnMatrix.as"), ScriptSource, TEXT("ACoverageStructMapPrimitiveMatrixActor"));
		ASSERT_THAT(IsNotNull(ScriptClass, TEXT("UStruct primitive map matrix actor should compile")));
		if (ScriptClass == nullptr)
		{
			return;
		}

		FActorTestSpawner Spawner;
		Spawner.InitializeGameSubsystems();
		ASSERT_THAT(IsTrue(ScriptClass->IsChildOf(AActor::StaticClass())));
		AActor* Actor = &Spawner.SpawnActorAt<AActor>(FVector::ZeroVector, FRotator::ZeroRotator, FActorSpawnParameters(), ScriptClass);
		ASSERT_THAT(IsNotNull(Actor, TEXT("UStruct primitive map matrix actor should spawn")));
		if (Actor == nullptr)
		{
			return;
		}

		FMapProperty* BoolStructStorageProperty = FindFProperty<FMapProperty>(ScriptClass, TEXT("BoolStructInout"));
		FMapProperty* FloatStructStorageProperty = FindFProperty<FMapProperty>(ScriptClass, TEXT("FloatStructInout"));
		FMapProperty* ObjectStructStorageProperty = FindFProperty<FMapProperty>(ScriptClass, TEXT("ObjectStructInout"));
		FMapProperty* StructBoolStorageProperty = FindFProperty<FMapProperty>(ScriptClass, TEXT("StructBoolInout"));
		FMapProperty* StructFloatStorageProperty = FindFProperty<FMapProperty>(ScriptClass, TEXT("StructFloatInout"));
		ASSERT_THAT(IsNotNull(BoolStructStorageProperty, TEXT("TMap<bool,FStruct> inout storage should reflect")));
		ASSERT_THAT(IsNotNull(FloatStructStorageProperty, TEXT("TMap<float,FStruct> inout storage should reflect")));
		ASSERT_THAT(IsNotNull(ObjectStructStorageProperty, TEXT("TMap<UObject,FStruct> inout storage should reflect")));
		ASSERT_THAT(IsNotNull(StructBoolStorageProperty, TEXT("TMap<FStruct,bool> inout storage should reflect")));
		ASSERT_THAT(IsNotNull(StructFloatStorageProperty, TEXT("TMap<FStruct,float> inout storage should reflect")));
		if (BoolStructStorageProperty == nullptr || FloatStructStorageProperty == nullptr || ObjectStructStorageProperty == nullptr
			|| StructBoolStorageProperty == nullptr || StructFloatStorageProperty == nullptr)
		{
			return;
		}

		FStructProperty* BoolStructValueProperty = CastField<FStructProperty>(BoolStructStorageProperty->ValueProp);
		FStructProperty* FloatStructValueProperty = CastField<FStructProperty>(FloatStructStorageProperty->ValueProp);
		FStructProperty* ObjectStructValueProperty = CastField<FStructProperty>(ObjectStructStorageProperty->ValueProp);
		FStructProperty* StructBoolKeyProperty = CastField<FStructProperty>(StructBoolStorageProperty->KeyProp);
		FStructProperty* StructFloatKeyProperty = CastField<FStructProperty>(StructFloatStorageProperty->KeyProp);
		ASSERT_THAT(IsNotNull(CastField<FBoolProperty>(BoolStructStorageProperty->KeyProp),
			TEXT("TMap<bool,FStruct> key should reflect as FBoolProperty")));
		ASSERT_THAT(IsNotNull(BoolStructValueProperty, TEXT("TMap<bool,FStruct> value should expose the AS value struct")));
		ASSERT_THAT(IsNotNull(CastField<FScriptFloatProperty>(FloatStructStorageProperty->KeyProp),
			TEXT("TMap<float,FStruct> key should reflect as script float storage")));
		ASSERT_THAT(IsNotNull(FloatStructValueProperty, TEXT("TMap<float,FStruct> value should expose the AS value struct")));
		ASSERT_THAT(IsNotNull(CastField<FObjectProperty>(ObjectStructStorageProperty->KeyProp),
			TEXT("TMap<UObject,FStruct> key should reflect as FObjectProperty")));
		ASSERT_THAT(IsNotNull(ObjectStructValueProperty, TEXT("TMap<UObject,FStruct> value should expose the AS value struct")));
		ASSERT_THAT(IsNotNull(StructBoolKeyProperty, TEXT("TMap<FStruct,bool> key should expose the AS key struct")));
		ASSERT_THAT(IsNotNull(CastField<FBoolProperty>(StructBoolStorageProperty->ValueProp),
			TEXT("TMap<FStruct,bool> value should reflect as FBoolProperty")));
		ASSERT_THAT(IsNotNull(StructFloatKeyProperty, TEXT("TMap<FStruct,float> key should expose the AS key struct")));
		ASSERT_THAT(IsNotNull(CastField<FScriptFloatProperty>(StructFloatStorageProperty->ValueProp),
			TEXT("TMap<FStruct,float> value should reflect as script float storage")));
		if (BoolStructValueProperty == nullptr || BoolStructValueProperty->Struct == nullptr
			|| FloatStructValueProperty == nullptr || FloatStructValueProperty->Struct == nullptr
			|| ObjectStructValueProperty == nullptr || ObjectStructValueProperty->Struct == nullptr
			|| StructBoolKeyProperty == nullptr || StructBoolKeyProperty->Struct == nullptr
			|| StructFloatKeyProperty == nullptr || StructFloatKeyProperty->Struct == nullptr)
		{
			return;
		}
		ASSERT_THAT(AreEqual(BoolStructValueProperty->Struct, FloatStructValueProperty->Struct,
			TEXT("TMap<bool,FStruct> and TMap<float,FStruct> should reuse the same value UScriptStruct")));
		ASSERT_THAT(AreEqual(BoolStructValueProperty->Struct, ObjectStructValueProperty->Struct,
			TEXT("TMap<bool,FStruct> and TMap<UObject,FStruct> should reuse the same value UScriptStruct")));
		ASSERT_THAT(AreEqual(StructBoolKeyProperty->Struct, StructFloatKeyProperty->Struct,
			TEXT("TMap<FStruct,bool> and TMap<FStruct,float> should reuse the same key UScriptStruct")));

		FIntProperty* ValueScoreProperty = FindFProperty<FIntProperty>(BoolStructValueProperty->Struct, TEXT("Score"));
		FStrProperty* ValueLabelProperty = FindFProperty<FStrProperty>(BoolStructValueProperty->Struct, TEXT("Label"));
		FIntProperty* KeyIDProperty = FindFProperty<FIntProperty>(StructBoolKeyProperty->Struct, TEXT("ID"));
		FNameProperty* KeyTagProperty = FindFProperty<FNameProperty>(StructBoolKeyProperty->Struct, TEXT("Tag"));
		ASSERT_THAT(IsNotNull(ValueScoreProperty, TEXT("Map primitive value struct should expose Score")));
		ASSERT_THAT(IsNotNull(ValueLabelProperty, TEXT("Map primitive value struct should expose Label")));
		ASSERT_THAT(IsNotNull(KeyIDProperty, TEXT("Map primitive key struct should expose ID")));
		ASSERT_THAT(IsNotNull(KeyTagProperty, TEXT("Map primitive key struct should expose Tag")));
		if (ValueScoreProperty == nullptr || ValueLabelProperty == nullptr || KeyIDProperty == nullptr || KeyTagProperty == nullptr)
		{
			return;
		}

		FProperty* ParamProperty = nullptr;
		void* ParamSlot = nullptr;
		FMapProperty* MapProperty = nullptr;
		UFunction* ReturnMapFunction = nullptr;
		FMapProperty* MapReturnProperty = nullptr;
		void* ReturnSlot = nullptr;
		int32 Count = 0;
		const FStructProperty* StructValueProperty = nullptr;
		const void* StructValueAddress = nullptr;

		FFunctionInvoker BoolStructValueInvoker(*TestRunner, Actor, TEXT("CountBoolStructValue"));
		ASSERT_THAT(IsTrue(BoolStructValueInvoker.IsValid(), TEXT("CountBoolStructValue should be invokable")));
		if (!BoolStructValueInvoker.IsValid())
		{
			return;
		}
		ASSERT_THAT(IsTrue(BoolStructValueInvoker.AddParamSlot(ParamProperty, ParamSlot),
			TEXT("CountBoolStructValue should expose TMap<bool,FStruct> parameter slot")));
		MapProperty = CastField<FMapProperty>(ParamProperty);
		ASSERT_THAT(IsNotNull(MapProperty, TEXT("TMap<bool,FStruct> value parameter should reflect as FMapProperty")));
		if (ParamSlot == nullptr || MapProperty == nullptr)
		{
			return;
		}
		ASSERT_THAT(IsTrue(AddSimpleKeyStructValueToMap<FBoolProperty, bool>(*TestRunner, *MapProperty, ParamSlot,
			true, *ValueScoreProperty, *ValueLabelProperty, 101, FString(TEXT("BoolValueTrue")))));
		ASSERT_THAT(IsTrue(AddSimpleKeyStructValueToMap<FBoolProperty, bool>(*TestRunner, *MapProperty, ParamSlot,
			false, *ValueScoreProperty, *ValueLabelProperty, 102, FString(TEXT("BoolValueFalse")))));
		ASSERT_THAT(AreEqual(2, BoolStructValueInvoker.CallAndReturn<int32>(0),
			TEXT("TMap<bool,FStruct> by-value parameter should count caller-provided entries")));
		ASSERT_THAT(IsTrue(VerifyByPath<FIntProperty, int32>(*TestRunner, Actor, TEXT("BoolStructValueCount"), 2,
			TEXT("TMap<bool,FStruct> by-value call should update script-side count"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("BoolStructValuePreserved"), true,
			TEXT("TMap<bool,FStruct> by-value call should preserve bool key and struct value"))));

		FFunctionInvoker BoolStructInInvoker(*TestRunner, Actor, TEXT("CountBoolStructIn"));
		ASSERT_THAT(IsTrue(BoolStructInInvoker.IsValid(), TEXT("CountBoolStructIn should be invokable")));
		if (!BoolStructInInvoker.IsValid())
		{
			return;
		}
		ASSERT_THAT(IsTrue(BoolStructInInvoker.AddParamSlot(ParamProperty, ParamSlot),
			TEXT("CountBoolStructIn should expose TMap<bool,FStruct> const-ref parameter slot")));
		MapProperty = CastField<FMapProperty>(ParamProperty);
		ASSERT_THAT(IsNotNull(MapProperty, TEXT("TMap<bool,FStruct> &in parameter should reflect as FMapProperty")));
		if (ParamSlot == nullptr || MapProperty == nullptr)
		{
			return;
		}
		ASSERT_THAT(IsTrue(AddSimpleKeyStructValueToMap<FBoolProperty, bool>(*TestRunner, *MapProperty, ParamSlot,
			true, *ValueScoreProperty, *ValueLabelProperty, 111, FString(TEXT("BoolInTrue")))));
		ASSERT_THAT(IsTrue(AddSimpleKeyStructValueToMap<FBoolProperty, bool>(*TestRunner, *MapProperty, ParamSlot,
			false, *ValueScoreProperty, *ValueLabelProperty, 112, FString(TEXT("BoolInFalse")))));
		ASSERT_THAT(AreEqual(2, BoolStructInInvoker.CallAndReturn<int32>(0),
			TEXT("TMap<bool,FStruct> const-ref parameter should count caller-provided entries")));
		ASSERT_THAT(IsTrue(VerifyByPath<FIntProperty, int32>(*TestRunner, Actor, TEXT("BoolStructInCount"), 2,
			TEXT("TMap<bool,FStruct> const-ref call should update script-side count"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("BoolStructInPreserved"), true,
			TEXT("TMap<bool,FStruct> const-ref call should preserve bool key and struct value"))));

		FFunctionInvoker BoolStructOutInvoker(*TestRunner, Actor, TEXT("FillBoolStructOut"));
		ASSERT_THAT(IsTrue(BoolStructOutInvoker.IsValid(), TEXT("FillBoolStructOut should be invokable")));
		if (!BoolStructOutInvoker.IsValid())
		{
			return;
		}
		ASSERT_THAT(IsTrue(BoolStructOutInvoker.AddParamSlot(ParamProperty, ParamSlot),
			TEXT("FillBoolStructOut should expose TMap<bool,FStruct> out parameter slot")));
		MapProperty = CastField<FMapProperty>(ParamProperty);
		ASSERT_THAT(IsNotNull(MapProperty, TEXT("TMap<bool,FStruct> &out parameter should reflect as FMapProperty")));
		if (ParamSlot == nullptr || MapProperty == nullptr)
		{
			return;
		}
		ASSERT_THAT(IsTrue(BoolStructOutInvoker.Call(), TEXT("FillBoolStructOut should execute through reflection")));
		FScriptMapHelper BoolStructOutHelper(MapProperty, ParamSlot);
		ASSERT_THAT(AreEqual(2, BoolStructOutHelper.Num(), TEXT("TMap<bool,FStruct> &out should write two entries")));
		ASSERT_THAT(IsTrue(GetSimpleKeyStructMapValue<FBoolProperty, bool>(
			*TestRunner, *MapProperty, ParamSlot, false, StructValueProperty, StructValueAddress)));
		if (StructValueProperty == nullptr || StructValueAddress == nullptr)
		{
			return;
		}
		ASSERT_THAT(IsTrue(ExpectStructScoreLabelFields(*TestRunner, *ValueScoreProperty, *ValueLabelProperty, StructValueAddress,
			122, FString(TEXT("BoolOutFalse")), TEXT("TMap<bool,FStruct> &out value"))));

		FFunctionInvoker BoolStructInoutInvoker(*TestRunner, Actor, TEXT("MutateBoolStructInout"));
		ASSERT_THAT(IsTrue(BoolStructInoutInvoker.IsValid(), TEXT("MutateBoolStructInout should be invokable")));
		if (!BoolStructInoutInvoker.IsValid())
		{
			return;
		}
		ASSERT_THAT(IsTrue(BoolStructInoutInvoker.AddParamSlot(ParamProperty, ParamSlot),
			TEXT("MutateBoolStructInout should expose TMap<bool,FStruct> inout parameter slot")));
		MapProperty = CastField<FMapProperty>(ParamProperty);
		ASSERT_THAT(IsNotNull(MapProperty, TEXT("TMap<bool,FStruct> &inout parameter should reflect as FMapProperty")));
		if (ParamSlot == nullptr || MapProperty == nullptr)
		{
			return;
		}
		ASSERT_THAT(IsTrue(AddSimpleKeyStructValueToMap<FBoolProperty, bool>(*TestRunner, *MapProperty, ParamSlot,
			true, *ValueScoreProperty, *ValueLabelProperty, 131, FString(TEXT("BoolInoutTrue")))));
		ASSERT_THAT(IsTrue(BoolStructInoutInvoker.Call(), TEXT("MutateBoolStructInout should execute through reflection")));
		FScriptMapHelper BoolStructInoutHelper(MapProperty, ParamSlot);
		ASSERT_THAT(AreEqual(2, BoolStructInoutHelper.Num(), TEXT("TMap<bool,FStruct> &inout should add one entry")));
		StructValueProperty = nullptr;
		StructValueAddress = nullptr;
		ASSERT_THAT(IsTrue(GetSimpleKeyStructMapValue<FBoolProperty, bool>(
			*TestRunner, *MapProperty, ParamSlot, true, StructValueProperty, StructValueAddress)));
		if (StructValueProperty == nullptr || StructValueAddress == nullptr)
		{
			return;
		}
		ASSERT_THAT(IsTrue(ExpectStructScoreLabelFields(*TestRunner, *ValueScoreProperty, *ValueLabelProperty, StructValueAddress,
			231, FString(TEXT("BoolInoutMutated")), TEXT("TMap<bool,FStruct> &inout mutated value"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("BoolStructInoutSawOriginal"), true,
			TEXT("TMap<bool,FStruct> &inout should read caller-provided entries"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("BoolStructInoutMutated"), true,
			TEXT("TMap<bool,FStruct> &inout should update script-side state"))));
		ASSERT_THAT(IsTrue(GetMapNumByPath(*TestRunner, Actor, TEXT("BoolStructInout"), Count),
			TEXT("TMap<bool,FStruct> &inout storage count should be readable")));
		ASSERT_THAT(AreEqual(2, Count, TEXT("TMap<bool,FStruct> &inout storage should contain two entries")));

		FFunctionInvoker BoolStructReturnInvoker(*TestRunner, Actor, TEXT("ReturnBoolStruct"));
		ASSERT_THAT(IsTrue(BoolStructReturnInvoker.IsValid(), TEXT("ReturnBoolStruct should be invokable")));
		if (!BoolStructReturnInvoker.IsValid())
		{
			return;
		}
		ASSERT_THAT(IsTrue(BoolStructReturnInvoker.Call(), TEXT("ReturnBoolStruct should execute through reflection")));
		ReturnMapFunction = Actor->FindFunction(TEXT("ReturnBoolStruct"));
		ASSERT_THAT(IsNotNull(ReturnMapFunction, TEXT("ReturnBoolStruct should reflect as a UFunction")));
		if (ReturnMapFunction == nullptr)
		{
			return;
		}
		MapReturnProperty = CastField<FMapProperty>(ReturnMapFunction->GetReturnProperty());
		ASSERT_THAT(IsNotNull(MapReturnProperty, TEXT("TMap<bool,FStruct> return should reflect as FMapProperty")));
		if (MapReturnProperty == nullptr)
		{
			return;
		}
		ReturnSlot = MapReturnProperty->ContainerPtrToValuePtr<void>(BoolStructReturnInvoker.GetParamsMemory());
		ASSERT_THAT(IsNotNull(ReturnSlot, TEXT("TMap<bool,FStruct> return slot should be readable")));
		if (ReturnSlot == nullptr)
		{
			return;
		}
		FScriptMapHelper BoolStructReturnHelper(MapReturnProperty, ReturnSlot);
		ASSERT_THAT(AreEqual(2, BoolStructReturnHelper.Num(), TEXT("TMap<bool,FStruct> return should contain two entries")));
		StructValueProperty = nullptr;
		StructValueAddress = nullptr;
		ASSERT_THAT(IsTrue(GetSimpleKeyStructMapValue<FBoolProperty, bool>(
			*TestRunner, *MapReturnProperty, ReturnSlot, false, StructValueProperty, StructValueAddress)));
		if (StructValueProperty == nullptr || StructValueAddress == nullptr)
		{
			return;
		}
		ASSERT_THAT(IsTrue(ExpectStructScoreLabelFields(*TestRunner, *ValueScoreProperty, *ValueLabelProperty, StructValueAddress,
			142, FString(TEXT("BoolReturnFalse")), TEXT("TMap<bool,FStruct> return value"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("BoolStructReturnPreserved"), true,
			TEXT("TMap<bool,FStruct> return should preserve script-side Find behavior"))));

		FFunctionInvoker FloatStructValueInvoker(*TestRunner, Actor, TEXT("CountFloatStructValue"));
		ASSERT_THAT(IsTrue(FloatStructValueInvoker.IsValid(), TEXT("CountFloatStructValue should be invokable")));
		if (!FloatStructValueInvoker.IsValid())
		{
			return;
		}
		ASSERT_THAT(IsTrue(FloatStructValueInvoker.AddParamSlot(ParamProperty, ParamSlot),
			TEXT("CountFloatStructValue should expose TMap<float,FStruct> parameter slot")));
		MapProperty = CastField<FMapProperty>(ParamProperty);
		ASSERT_THAT(IsNotNull(MapProperty, TEXT("TMap<float,FStruct> value parameter should reflect as FMapProperty")));
		if (ParamSlot == nullptr || MapProperty == nullptr)
		{
			return;
		}
		ASSERT_THAT(IsTrue(AddSimpleKeyStructValueToMap<FScriptFloatProperty, FScriptFloatValue>(*TestRunner, *MapProperty, ParamSlot,
			101.5, *ValueScoreProperty, *ValueLabelProperty, 101, FString(TEXT("FloatValueA")))));
		ASSERT_THAT(IsTrue(AddSimpleKeyStructValueToMap<FScriptFloatProperty, FScriptFloatValue>(*TestRunner, *MapProperty, ParamSlot,
			102.5, *ValueScoreProperty, *ValueLabelProperty, 102, FString(TEXT("FloatValueB")))));
		ASSERT_THAT(AreEqual(2, FloatStructValueInvoker.CallAndReturn<int32>(0),
			TEXT("TMap<float,FStruct> by-value parameter should count caller-provided entries")));
		ASSERT_THAT(IsTrue(VerifyByPath<FIntProperty, int32>(*TestRunner, Actor, TEXT("FloatStructValueCount"), 2,
			TEXT("TMap<float,FStruct> by-value call should update script-side count"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("FloatStructValuePreserved"), true,
			TEXT("TMap<float,FStruct> by-value call should preserve float key and struct value"))));

		FFunctionInvoker FloatStructInInvoker(*TestRunner, Actor, TEXT("CountFloatStructIn"));
		ASSERT_THAT(IsTrue(FloatStructInInvoker.IsValid(), TEXT("CountFloatStructIn should be invokable")));
		if (!FloatStructInInvoker.IsValid())
		{
			return;
		}
		ASSERT_THAT(IsTrue(FloatStructInInvoker.AddParamSlot(ParamProperty, ParamSlot),
			TEXT("CountFloatStructIn should expose TMap<float,FStruct> const-ref parameter slot")));
		MapProperty = CastField<FMapProperty>(ParamProperty);
		ASSERT_THAT(IsNotNull(MapProperty, TEXT("TMap<float,FStruct> &in parameter should reflect as FMapProperty")));
		if (ParamSlot == nullptr || MapProperty == nullptr)
		{
			return;
		}
		ASSERT_THAT(IsTrue(AddSimpleKeyStructValueToMap<FScriptFloatProperty, FScriptFloatValue>(*TestRunner, *MapProperty, ParamSlot,
			111.5, *ValueScoreProperty, *ValueLabelProperty, 111, FString(TEXT("FloatInA")))));
		ASSERT_THAT(IsTrue(AddSimpleKeyStructValueToMap<FScriptFloatProperty, FScriptFloatValue>(*TestRunner, *MapProperty, ParamSlot,
			112.5, *ValueScoreProperty, *ValueLabelProperty, 112, FString(TEXT("FloatInB")))));
		ASSERT_THAT(AreEqual(2, FloatStructInInvoker.CallAndReturn<int32>(0),
			TEXT("TMap<float,FStruct> const-ref parameter should count caller-provided entries")));
		ASSERT_THAT(IsTrue(VerifyByPath<FIntProperty, int32>(*TestRunner, Actor, TEXT("FloatStructInCount"), 2,
			TEXT("TMap<float,FStruct> const-ref call should update script-side count"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("FloatStructInPreserved"), true,
			TEXT("TMap<float,FStruct> const-ref call should preserve float key and struct value"))));

		FFunctionInvoker FloatStructOutInvoker(*TestRunner, Actor, TEXT("FillFloatStructOut"));
		ASSERT_THAT(IsTrue(FloatStructOutInvoker.IsValid(), TEXT("FillFloatStructOut should be invokable")));
		if (!FloatStructOutInvoker.IsValid())
		{
			return;
		}
		ASSERT_THAT(IsTrue(FloatStructOutInvoker.AddParamSlot(ParamProperty, ParamSlot),
			TEXT("FillFloatStructOut should expose TMap<float,FStruct> out parameter slot")));
		MapProperty = CastField<FMapProperty>(ParamProperty);
		ASSERT_THAT(IsNotNull(MapProperty, TEXT("TMap<float,FStruct> &out parameter should reflect as FMapProperty")));
		if (ParamSlot == nullptr || MapProperty == nullptr)
		{
			return;
		}
		ASSERT_THAT(IsTrue(FloatStructOutInvoker.Call(), TEXT("FillFloatStructOut should execute through reflection")));
		FScriptMapHelper FloatStructOutHelper(MapProperty, ParamSlot);
		ASSERT_THAT(AreEqual(2, FloatStructOutHelper.Num(), TEXT("TMap<float,FStruct> &out should write two entries")));
		StructValueProperty = nullptr;
		StructValueAddress = nullptr;
		ASSERT_THAT(IsTrue(GetSimpleKeyStructMapValue<FScriptFloatProperty, FScriptFloatValue>(
			*TestRunner, *MapProperty, ParamSlot, 122.5, StructValueProperty, StructValueAddress)));
		if (StructValueProperty == nullptr || StructValueAddress == nullptr)
		{
			return;
		}
		ASSERT_THAT(IsTrue(ExpectStructScoreLabelFields(*TestRunner, *ValueScoreProperty, *ValueLabelProperty, StructValueAddress,
			122, FString(TEXT("FloatOutB")), TEXT("TMap<float,FStruct> &out value"))));

		FFunctionInvoker FloatStructInoutInvoker(*TestRunner, Actor, TEXT("MutateFloatStructInout"));
		ASSERT_THAT(IsTrue(FloatStructInoutInvoker.IsValid(), TEXT("MutateFloatStructInout should be invokable")));
		if (!FloatStructInoutInvoker.IsValid())
		{
			return;
		}
		ASSERT_THAT(IsTrue(FloatStructInoutInvoker.AddParamSlot(ParamProperty, ParamSlot),
			TEXT("MutateFloatStructInout should expose TMap<float,FStruct> inout parameter slot")));
		MapProperty = CastField<FMapProperty>(ParamProperty);
		ASSERT_THAT(IsNotNull(MapProperty, TEXT("TMap<float,FStruct> &inout parameter should reflect as FMapProperty")));
		if (ParamSlot == nullptr || MapProperty == nullptr)
		{
			return;
		}
		ASSERT_THAT(IsTrue(AddSimpleKeyStructValueToMap<FScriptFloatProperty, FScriptFloatValue>(*TestRunner, *MapProperty, ParamSlot,
			131.5, *ValueScoreProperty, *ValueLabelProperty, 131, FString(TEXT("FloatInoutA")))));
		ASSERT_THAT(IsTrue(FloatStructInoutInvoker.Call(), TEXT("MutateFloatStructInout should execute through reflection")));
		FScriptMapHelper FloatStructInoutHelper(MapProperty, ParamSlot);
		ASSERT_THAT(AreEqual(2, FloatStructInoutHelper.Num(), TEXT("TMap<float,FStruct> &inout should add one entry")));
		StructValueProperty = nullptr;
		StructValueAddress = nullptr;
		ASSERT_THAT(IsTrue(GetSimpleKeyStructMapValue<FScriptFloatProperty, FScriptFloatValue>(
			*TestRunner, *MapProperty, ParamSlot, 131.5, StructValueProperty, StructValueAddress)));
		if (StructValueProperty == nullptr || StructValueAddress == nullptr)
		{
			return;
		}
		ASSERT_THAT(IsTrue(ExpectStructScoreLabelFields(*TestRunner, *ValueScoreProperty, *ValueLabelProperty, StructValueAddress,
			231, FString(TEXT("FloatInoutMutated")), TEXT("TMap<float,FStruct> &inout mutated value"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("FloatStructInoutSawOriginal"), true,
			TEXT("TMap<float,FStruct> &inout should read caller-provided entries"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("FloatStructInoutMutated"), true,
			TEXT("TMap<float,FStruct> &inout should update script-side state"))));
		ASSERT_THAT(IsTrue(GetMapNumByPath(*TestRunner, Actor, TEXT("FloatStructInout"), Count),
			TEXT("TMap<float,FStruct> &inout storage count should be readable")));
		ASSERT_THAT(AreEqual(2, Count, TEXT("TMap<float,FStruct> &inout storage should contain two entries")));

		FFunctionInvoker FloatStructReturnInvoker(*TestRunner, Actor, TEXT("ReturnFloatStruct"));
		ASSERT_THAT(IsTrue(FloatStructReturnInvoker.IsValid(), TEXT("ReturnFloatStruct should be invokable")));
		if (!FloatStructReturnInvoker.IsValid())
		{
			return;
		}
		ASSERT_THAT(IsTrue(FloatStructReturnInvoker.Call(), TEXT("ReturnFloatStruct should execute through reflection")));
		ReturnMapFunction = Actor->FindFunction(TEXT("ReturnFloatStruct"));
		ASSERT_THAT(IsNotNull(ReturnMapFunction, TEXT("ReturnFloatStruct should reflect as a UFunction")));
		if (ReturnMapFunction == nullptr)
		{
			return;
		}
		MapReturnProperty = CastField<FMapProperty>(ReturnMapFunction->GetReturnProperty());
		ASSERT_THAT(IsNotNull(MapReturnProperty, TEXT("TMap<float,FStruct> return should reflect as FMapProperty")));
		if (MapReturnProperty == nullptr)
		{
			return;
		}
		ReturnSlot = MapReturnProperty->ContainerPtrToValuePtr<void>(FloatStructReturnInvoker.GetParamsMemory());
		ASSERT_THAT(IsNotNull(ReturnSlot, TEXT("TMap<float,FStruct> return slot should be readable")));
		if (ReturnSlot == nullptr)
		{
			return;
		}
		FScriptMapHelper FloatStructReturnHelper(MapReturnProperty, ReturnSlot);
		ASSERT_THAT(AreEqual(2, FloatStructReturnHelper.Num(), TEXT("TMap<float,FStruct> return should contain two entries")));
		StructValueProperty = nullptr;
		StructValueAddress = nullptr;
		ASSERT_THAT(IsTrue(GetSimpleKeyStructMapValue<FScriptFloatProperty, FScriptFloatValue>(
			*TestRunner, *MapReturnProperty, ReturnSlot, 142.5, StructValueProperty, StructValueAddress)));
		if (StructValueProperty == nullptr || StructValueAddress == nullptr)
		{
			return;
		}
		ASSERT_THAT(IsTrue(ExpectStructScoreLabelFields(*TestRunner, *ValueScoreProperty, *ValueLabelProperty, StructValueAddress,
			142, FString(TEXT("FloatReturnB")), TEXT("TMap<float,FStruct> return value"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("FloatStructReturnPreserved"), true,
			TEXT("TMap<float,FStruct> return should preserve script-side Find behavior"))));

		UClass* KeyObjectClass = Runtime.CompiledOwner->FindScriptClass(TEXT("UCoverageStructMapPrimitiveKeyObject"));
		ASSERT_THAT(IsNotNull(KeyObjectClass, TEXT("UStruct primitive map key object class should be generated")));
		if (KeyObjectClass == nullptr)
		{
			return;
		}
		FIntProperty* ObjectKeyValueProperty = FindFProperty<FIntProperty>(KeyObjectClass, TEXT("Value"));
		ASSERT_THAT(IsNotNull(ObjectKeyValueProperty, TEXT("Object map key should expose Value")));
		if (ObjectKeyValueProperty == nullptr)
		{
			return;
		}
		auto MakeObjectKeyValue = [KeyObjectClass, ObjectKeyValueProperty](int32 Value) -> UObject*
		{
			UObject* Object = NewObject<UObject>(GetTransientPackage(), KeyObjectClass, NAME_None, RF_Transient);
			if (Object != nullptr)
			{
				ObjectKeyValueProperty->SetPropertyValue_InContainer(Object, Value);
			}
			return Object;
		};
		UObject* ObjectValueA = MakeObjectKeyValue(201);
		UObject* ObjectValueB = MakeObjectKeyValue(202);
		UObject* ObjectInA = MakeObjectKeyValue(211);
		UObject* ObjectInB = MakeObjectKeyValue(212);
		UObject* ObjectInoutA = MakeObjectKeyValue(231);
		ASSERT_THAT(IsNotNull(ObjectValueA, TEXT("Object struct key value A should be created")));
		ASSERT_THAT(IsNotNull(ObjectValueB, TEXT("Object struct key value B should be created")));
		ASSERT_THAT(IsNotNull(ObjectInA, TEXT("Object struct key in A should be created")));
		ASSERT_THAT(IsNotNull(ObjectInB, TEXT("Object struct key in B should be created")));
		ASSERT_THAT(IsNotNull(ObjectInoutA, TEXT("Object struct key inout A should be created")));
		if (ObjectValueA == nullptr || ObjectValueB == nullptr || ObjectInA == nullptr || ObjectInB == nullptr || ObjectInoutA == nullptr)
		{
			return;
		}

		FFunctionInvoker ObjectStructValueInvoker(*TestRunner, Actor, TEXT("CountObjectStructValue"));
		ASSERT_THAT(IsTrue(ObjectStructValueInvoker.IsValid(), TEXT("CountObjectStructValue should be invokable")));
		if (!ObjectStructValueInvoker.IsValid())
		{
			return;
		}
		ASSERT_THAT(IsTrue(ObjectStructValueInvoker.AddParamSlot(ParamProperty, ParamSlot),
			TEXT("CountObjectStructValue should expose TMap<UObject,FStruct> parameter slot")));
		MapProperty = CastField<FMapProperty>(ParamProperty);
		ASSERT_THAT(IsNotNull(MapProperty, TEXT("TMap<UObject,FStruct> value parameter should reflect as FMapProperty")));
		if (ParamSlot == nullptr || MapProperty == nullptr)
		{
			return;
		}
		ASSERT_THAT(IsTrue(AddObjectKeyStructValueToMap(*TestRunner, *MapProperty, ParamSlot,
			ObjectValueA, *ValueScoreProperty, *ValueLabelProperty, 201, FString(TEXT("ObjectValueA")))));
		ASSERT_THAT(IsTrue(AddObjectKeyStructValueToMap(*TestRunner, *MapProperty, ParamSlot,
			ObjectValueB, *ValueScoreProperty, *ValueLabelProperty, 202, FString(TEXT("ObjectValueB")))));
		ASSERT_THAT(AreEqual(2, ObjectStructValueInvoker.CallAndReturn<int32>(0),
			TEXT("TMap<UObject,FStruct> by-value parameter should count caller-provided entries")));
		ASSERT_THAT(IsTrue(VerifyByPath<FIntProperty, int32>(*TestRunner, Actor, TEXT("ObjectStructValueCount"), 2,
			TEXT("TMap<UObject,FStruct> by-value call should update script-side count"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("ObjectStructValuePreserved"), true,
			TEXT("TMap<UObject,FStruct> by-value call should preserve object key and struct value"))));

		FFunctionInvoker ObjectStructInInvoker(*TestRunner, Actor, TEXT("CountObjectStructIn"));
		ASSERT_THAT(IsTrue(ObjectStructInInvoker.IsValid(), TEXT("CountObjectStructIn should be invokable")));
		if (!ObjectStructInInvoker.IsValid())
		{
			return;
		}
		ASSERT_THAT(IsTrue(ObjectStructInInvoker.AddParamSlot(ParamProperty, ParamSlot),
			TEXT("CountObjectStructIn should expose TMap<UObject,FStruct> const-ref parameter slot")));
		MapProperty = CastField<FMapProperty>(ParamProperty);
		ASSERT_THAT(IsNotNull(MapProperty, TEXT("TMap<UObject,FStruct> &in parameter should reflect as FMapProperty")));
		if (ParamSlot == nullptr || MapProperty == nullptr)
		{
			return;
		}
		ASSERT_THAT(IsTrue(AddObjectKeyStructValueToMap(*TestRunner, *MapProperty, ParamSlot,
			ObjectInA, *ValueScoreProperty, *ValueLabelProperty, 211, FString(TEXT("ObjectInA")))));
		ASSERT_THAT(IsTrue(AddObjectKeyStructValueToMap(*TestRunner, *MapProperty, ParamSlot,
			ObjectInB, *ValueScoreProperty, *ValueLabelProperty, 212, FString(TEXT("ObjectInB")))));
		ASSERT_THAT(AreEqual(2, ObjectStructInInvoker.CallAndReturn<int32>(0),
			TEXT("TMap<UObject,FStruct> const-ref parameter should count caller-provided entries")));
		ASSERT_THAT(IsTrue(VerifyByPath<FIntProperty, int32>(*TestRunner, Actor, TEXT("ObjectStructInCount"), 2,
			TEXT("TMap<UObject,FStruct> const-ref call should update script-side count"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("ObjectStructInPreserved"), true,
			TEXT("TMap<UObject,FStruct> const-ref call should preserve object key and struct value"))));

		FFunctionInvoker ObjectStructOutInvoker(*TestRunner, Actor, TEXT("FillObjectStructOut"));
		ASSERT_THAT(IsTrue(ObjectStructOutInvoker.IsValid(), TEXT("FillObjectStructOut should be invokable")));
		if (!ObjectStructOutInvoker.IsValid())
		{
			return;
		}
		ASSERT_THAT(IsTrue(ObjectStructOutInvoker.AddParamSlot(ParamProperty, ParamSlot),
			TEXT("FillObjectStructOut should expose TMap<UObject,FStruct> out parameter slot")));
		MapProperty = CastField<FMapProperty>(ParamProperty);
		ASSERT_THAT(IsNotNull(MapProperty, TEXT("TMap<UObject,FStruct> &out parameter should reflect as FMapProperty")));
		if (ParamSlot == nullptr || MapProperty == nullptr)
		{
			return;
		}
		ASSERT_THAT(IsTrue(ObjectStructOutInvoker.Call(), TEXT("FillObjectStructOut should execute through reflection")));
		FScriptMapHelper ObjectStructOutHelper(MapProperty, ParamSlot);
		ASSERT_THAT(AreEqual(2, ObjectStructOutHelper.Num(), TEXT("TMap<UObject,FStruct> &out should write two entries")));
		bool bFoundObjectStructOut = false;
		FObjectProperty* ObjectStructOutKeyProperty = CastField<FObjectProperty>(MapProperty->KeyProp);
		ASSERT_THAT(IsNotNull(ObjectStructOutKeyProperty, TEXT("TMap<UObject,FStruct> &out key should reflect as FObjectProperty")));
		if (ObjectStructOutKeyProperty == nullptr)
		{
			return;
		}
		for (int32 SparseIndex = 0; SparseIndex < ObjectStructOutHelper.GetMaxIndex(); ++SparseIndex)
		{
			if (!ObjectStructOutHelper.IsValidIndex(SparseIndex))
			{
				continue;
			}
			UObject* KeyObject = ObjectStructOutKeyProperty->GetObjectPropertyValue(ObjectStructOutHelper.GetKeyPtr(SparseIndex));
			const int32 KeyValue = KeyObject != nullptr ? ObjectKeyValueProperty->GetPropertyValue_InContainer(KeyObject) : INDEX_NONE;
			if (KeyValue == 222)
			{
				StructValueAddress = ObjectStructOutHelper.GetValuePtr(SparseIndex);
				bFoundObjectStructOut = true;
				break;
			}
		}
		ASSERT_THAT(IsTrue(bFoundObjectStructOut, TEXT("TMap<UObject,FStruct> &out should contain object key 222")));
		if (!bFoundObjectStructOut || StructValueAddress == nullptr)
		{
			return;
		}
		ASSERT_THAT(IsTrue(ExpectStructScoreLabelFields(*TestRunner, *ValueScoreProperty, *ValueLabelProperty, StructValueAddress,
			222, FString(TEXT("ObjectOutB")), TEXT("TMap<UObject,FStruct> &out value"))));

		FFunctionInvoker ObjectStructInoutInvoker(*TestRunner, Actor, TEXT("MutateObjectStructInout"));
		ASSERT_THAT(IsTrue(ObjectStructInoutInvoker.IsValid(), TEXT("MutateObjectStructInout should be invokable")));
		if (!ObjectStructInoutInvoker.IsValid())
		{
			return;
		}
		ASSERT_THAT(IsTrue(ObjectStructInoutInvoker.AddParamSlot(ParamProperty, ParamSlot),
			TEXT("MutateObjectStructInout should expose TMap<UObject,FStruct> inout parameter slot")));
		MapProperty = CastField<FMapProperty>(ParamProperty);
		ASSERT_THAT(IsNotNull(MapProperty, TEXT("TMap<UObject,FStruct> &inout parameter should reflect as FMapProperty")));
		if (ParamSlot == nullptr || MapProperty == nullptr)
		{
			return;
		}
		ASSERT_THAT(IsTrue(AddObjectKeyStructValueToMap(*TestRunner, *MapProperty, ParamSlot,
			ObjectInoutA, *ValueScoreProperty, *ValueLabelProperty, 231, FString(TEXT("ObjectInoutA")))));
		ASSERT_THAT(IsTrue(ObjectStructInoutInvoker.Call(), TEXT("MutateObjectStructInout should execute through reflection")));
		FScriptMapHelper ObjectStructInoutHelper(MapProperty, ParamSlot);
		ASSERT_THAT(AreEqual(2, ObjectStructInoutHelper.Num(), TEXT("TMap<UObject,FStruct> &inout should add one entry")));
		StructValueProperty = nullptr;
		StructValueAddress = nullptr;
		ASSERT_THAT(IsTrue(GetObjectKeyStructMapValue(
			*TestRunner, *MapProperty, ParamSlot, ObjectInoutA, StructValueProperty, StructValueAddress)));
		if (StructValueProperty == nullptr || StructValueAddress == nullptr)
		{
			return;
		}
		ASSERT_THAT(IsTrue(ExpectStructScoreLabelFields(*TestRunner, *ValueScoreProperty, *ValueLabelProperty, StructValueAddress,
			331, FString(TEXT("ObjectInoutMutated")), TEXT("TMap<UObject,FStruct> &inout mutated value"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("ObjectStructInoutSawOriginal"), true,
			TEXT("TMap<UObject,FStruct> &inout should read caller-provided entries"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("ObjectStructInoutMutated"), true,
			TEXT("TMap<UObject,FStruct> &inout should update script-side state"))));
		ASSERT_THAT(IsTrue(GetMapNumByPath(*TestRunner, Actor, TEXT("ObjectStructInout"), Count),
			TEXT("TMap<UObject,FStruct> &inout storage count should be readable")));
		ASSERT_THAT(AreEqual(2, Count, TEXT("TMap<UObject,FStruct> &inout storage should contain two entries")));

		FFunctionInvoker ObjectStructReturnInvoker(*TestRunner, Actor, TEXT("ReturnObjectStruct"));
		ASSERT_THAT(IsTrue(ObjectStructReturnInvoker.IsValid(), TEXT("ReturnObjectStruct should be invokable")));
		if (!ObjectStructReturnInvoker.IsValid())
		{
			return;
		}
		ASSERT_THAT(IsTrue(ObjectStructReturnInvoker.Call(), TEXT("ReturnObjectStruct should execute through reflection")));
		ReturnMapFunction = Actor->FindFunction(TEXT("ReturnObjectStruct"));
		ASSERT_THAT(IsNotNull(ReturnMapFunction, TEXT("ReturnObjectStruct should reflect as a UFunction")));
		if (ReturnMapFunction == nullptr)
		{
			return;
		}
		MapReturnProperty = CastField<FMapProperty>(ReturnMapFunction->GetReturnProperty());
		ASSERT_THAT(IsNotNull(MapReturnProperty, TEXT("TMap<UObject,FStruct> return should reflect as FMapProperty")));
		if (MapReturnProperty == nullptr)
		{
			return;
		}
		ReturnSlot = MapReturnProperty->ContainerPtrToValuePtr<void>(ObjectStructReturnInvoker.GetParamsMemory());
		ASSERT_THAT(IsNotNull(ReturnSlot, TEXT("TMap<UObject,FStruct> return slot should be readable")));
		if (ReturnSlot == nullptr)
		{
			return;
		}
		FScriptMapHelper ObjectStructReturnHelper(MapReturnProperty, ReturnSlot);
		ASSERT_THAT(AreEqual(2, ObjectStructReturnHelper.Num(), TEXT("TMap<UObject,FStruct> return should contain two entries")));
		FObjectProperty* ObjectStructReturnKeyProperty = CastField<FObjectProperty>(MapReturnProperty->KeyProp);
		ASSERT_THAT(IsNotNull(ObjectStructReturnKeyProperty, TEXT("TMap<UObject,FStruct> return key should reflect as FObjectProperty")));
		if (ObjectStructReturnKeyProperty == nullptr)
		{
			return;
		}
		bool bFoundObjectStructReturn = false;
		StructValueAddress = nullptr;
		for (int32 SparseIndex = 0; SparseIndex < ObjectStructReturnHelper.GetMaxIndex(); ++SparseIndex)
		{
			if (!ObjectStructReturnHelper.IsValidIndex(SparseIndex))
			{
				continue;
			}
			UObject* KeyObject = ObjectStructReturnKeyProperty->GetObjectPropertyValue(ObjectStructReturnHelper.GetKeyPtr(SparseIndex));
			const int32 KeyValue = KeyObject != nullptr ? ObjectKeyValueProperty->GetPropertyValue_InContainer(KeyObject) : INDEX_NONE;
			if (KeyValue == 242)
			{
				StructValueAddress = ObjectStructReturnHelper.GetValuePtr(SparseIndex);
				bFoundObjectStructReturn = true;
				break;
			}
		}
		ASSERT_THAT(IsTrue(bFoundObjectStructReturn, TEXT("TMap<UObject,FStruct> return should contain object key 242")));
		if (!bFoundObjectStructReturn || StructValueAddress == nullptr)
		{
			return;
		}
		ASSERT_THAT(IsTrue(ExpectStructScoreLabelFields(*TestRunner, *ValueScoreProperty, *ValueLabelProperty, StructValueAddress,
			242, FString(TEXT("ObjectReturnB")), TEXT("TMap<UObject,FStruct> return value"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("ObjectStructReturnPreserved"), true,
			TEXT("TMap<UObject,FStruct> return should preserve script-side iteration behavior"))));

		bool BoolValue = false;
		FFunctionInvoker StructBoolValueInvoker(*TestRunner, Actor, TEXT("CountStructBoolValue"));
		ASSERT_THAT(IsTrue(StructBoolValueInvoker.IsValid(), TEXT("CountStructBoolValue should be invokable")));
		if (!StructBoolValueInvoker.IsValid())
		{
			return;
		}
		ASSERT_THAT(IsTrue(StructBoolValueInvoker.AddParamSlot(ParamProperty, ParamSlot),
			TEXT("CountStructBoolValue should expose TMap<FStruct,bool> parameter slot")));
		MapProperty = CastField<FMapProperty>(ParamProperty);
		ASSERT_THAT(IsNotNull(MapProperty, TEXT("TMap<FStruct,bool> value parameter should reflect as FMapProperty")));
		if (ParamSlot == nullptr || MapProperty == nullptr)
		{
			return;
		}
		ASSERT_THAT(IsTrue(AddStructKeySimpleValueToMap<FBoolProperty, bool>(*TestRunner, *MapProperty, ParamSlot,
			*KeyIDProperty, *KeyTagProperty, 300, FName(TEXT("ValueTrue")), true)));
		ASSERT_THAT(IsTrue(AddStructKeySimpleValueToMap<FBoolProperty, bool>(*TestRunner, *MapProperty, ParamSlot,
			*KeyIDProperty, *KeyTagProperty, 301, FName(TEXT("ValueFalse")), false)));
		ASSERT_THAT(AreEqual(2, StructBoolValueInvoker.CallAndReturn<int32>(0),
			TEXT("TMap<FStruct,bool> by-value parameter should count caller-provided entries")));
		ASSERT_THAT(IsTrue(VerifyByPath<FIntProperty, int32>(*TestRunner, Actor, TEXT("StructBoolValueCount"), 2,
			TEXT("TMap<FStruct,bool> by-value call should update script-side count"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("StructBoolValuePreserved"), true,
			TEXT("TMap<FStruct,bool> by-value call should preserve struct key and bool value"))));

		FFunctionInvoker StructBoolInInvoker(*TestRunner, Actor, TEXT("CountStructBoolIn"));
		ASSERT_THAT(IsTrue(StructBoolInInvoker.IsValid(), TEXT("CountStructBoolIn should be invokable")));
		if (!StructBoolInInvoker.IsValid())
		{
			return;
		}
		ASSERT_THAT(IsTrue(StructBoolInInvoker.AddParamSlot(ParamProperty, ParamSlot),
			TEXT("CountStructBoolIn should expose TMap<FStruct,bool> const-ref parameter slot")));
		MapProperty = CastField<FMapProperty>(ParamProperty);
		ASSERT_THAT(IsNotNull(MapProperty, TEXT("TMap<FStruct,bool> &in parameter should reflect as FMapProperty")));
		if (ParamSlot == nullptr || MapProperty == nullptr)
		{
			return;
		}
		ASSERT_THAT(IsTrue(AddStructKeySimpleValueToMap<FBoolProperty, bool>(*TestRunner, *MapProperty, ParamSlot,
			*KeyIDProperty, *KeyTagProperty, 310, FName(TEXT("InTrue")), true)));
		ASSERT_THAT(IsTrue(AddStructKeySimpleValueToMap<FBoolProperty, bool>(*TestRunner, *MapProperty, ParamSlot,
			*KeyIDProperty, *KeyTagProperty, 311, FName(TEXT("InFalse")), false)));
		ASSERT_THAT(AreEqual(2, StructBoolInInvoker.CallAndReturn<int32>(0),
			TEXT("TMap<FStruct,bool> const-ref parameter should count caller-provided entries")));
		ASSERT_THAT(IsTrue(VerifyByPath<FIntProperty, int32>(*TestRunner, Actor, TEXT("StructBoolInCount"), 2,
			TEXT("TMap<FStruct,bool> const-ref call should update script-side count"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("StructBoolInPreserved"), true,
			TEXT("TMap<FStruct,bool> const-ref call should preserve struct key and bool value"))));

		FFunctionInvoker StructBoolOutInvoker(*TestRunner, Actor, TEXT("FillStructBoolOut"));
		ASSERT_THAT(IsTrue(StructBoolOutInvoker.IsValid(), TEXT("FillStructBoolOut should be invokable")));
		if (!StructBoolOutInvoker.IsValid())
		{
			return;
		}
		ASSERT_THAT(IsTrue(StructBoolOutInvoker.AddParamSlot(ParamProperty, ParamSlot),
			TEXT("FillStructBoolOut should expose TMap<FStruct,bool> out parameter slot")));
		MapProperty = CastField<FMapProperty>(ParamProperty);
		ASSERT_THAT(IsNotNull(MapProperty, TEXT("TMap<FStruct,bool> &out parameter should reflect as FMapProperty")));
		if (ParamSlot == nullptr || MapProperty == nullptr)
		{
			return;
		}
		ASSERT_THAT(IsTrue(StructBoolOutInvoker.Call(), TEXT("FillStructBoolOut should execute through reflection")));
		FScriptMapHelper StructBoolOutHelper(MapProperty, ParamSlot);
		ASSERT_THAT(AreEqual(2, StructBoolOutHelper.Num(), TEXT("TMap<FStruct,bool> &out should write two entries")));
		BoolValue = true;
		ASSERT_THAT(IsTrue(GetSimpleMapValueByStructKey<FBoolProperty, bool>(*TestRunner, *MapProperty, ParamSlot,
			*KeyIDProperty, *KeyTagProperty, 321, FName(TEXT("OutFalse")), BoolValue)));
		ASSERT_THAT(AreEqual(false, BoolValue, TEXT("TMap<FStruct,bool> &out should preserve bool values")));

		FFunctionInvoker StructBoolInoutInvoker(*TestRunner, Actor, TEXT("MutateStructBoolInout"));
		ASSERT_THAT(IsTrue(StructBoolInoutInvoker.IsValid(), TEXT("MutateStructBoolInout should be invokable")));
		if (!StructBoolInoutInvoker.IsValid())
		{
			return;
		}
		ASSERT_THAT(IsTrue(StructBoolInoutInvoker.AddParamSlot(ParamProperty, ParamSlot),
			TEXT("MutateStructBoolInout should expose TMap<FStruct,bool> inout parameter slot")));
		MapProperty = CastField<FMapProperty>(ParamProperty);
		ASSERT_THAT(IsNotNull(MapProperty, TEXT("TMap<FStruct,bool> &inout parameter should reflect as FMapProperty")));
		if (ParamSlot == nullptr || MapProperty == nullptr)
		{
			return;
		}
		ASSERT_THAT(IsTrue(AddStructKeySimpleValueToMap<FBoolProperty, bool>(*TestRunner, *MapProperty, ParamSlot,
			*KeyIDProperty, *KeyTagProperty, 330, FName(TEXT("InoutTrue")), true)));
		ASSERT_THAT(IsTrue(StructBoolInoutInvoker.Call(), TEXT("MutateStructBoolInout should execute through reflection")));
		FScriptMapHelper StructBoolInoutHelper(MapProperty, ParamSlot);
		ASSERT_THAT(AreEqual(2, StructBoolInoutHelper.Num(), TEXT("TMap<FStruct,bool> &inout should add one entry")));
		BoolValue = true;
		ASSERT_THAT(IsTrue(GetSimpleMapValueByStructKey<FBoolProperty, bool>(*TestRunner, *MapProperty, ParamSlot,
			*KeyIDProperty, *KeyTagProperty, 330, FName(TEXT("InoutTrue")), BoolValue)));
		ASSERT_THAT(AreEqual(false, BoolValue, TEXT("TMap<FStruct,bool> &inout should mutate existing value")));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("StructBoolInoutSawOriginal"), true,
			TEXT("TMap<FStruct,bool> &inout should read caller-provided entries"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("StructBoolInoutMutated"), true,
			TEXT("TMap<FStruct,bool> &inout should update script-side state"))));
		ASSERT_THAT(IsTrue(GetMapNumByPath(*TestRunner, Actor, TEXT("StructBoolInout"), Count),
			TEXT("TMap<FStruct,bool> &inout storage count should be readable")));
		ASSERT_THAT(AreEqual(2, Count, TEXT("TMap<FStruct,bool> &inout storage should contain two entries")));

		FFunctionInvoker StructBoolReturnInvoker(*TestRunner, Actor, TEXT("ReturnStructBool"));
		ASSERT_THAT(IsTrue(StructBoolReturnInvoker.IsValid(), TEXT("ReturnStructBool should be invokable")));
		if (!StructBoolReturnInvoker.IsValid())
		{
			return;
		}
		ASSERT_THAT(IsTrue(StructBoolReturnInvoker.Call(), TEXT("ReturnStructBool should execute through reflection")));
		ReturnMapFunction = Actor->FindFunction(TEXT("ReturnStructBool"));
		ASSERT_THAT(IsNotNull(ReturnMapFunction, TEXT("ReturnStructBool should reflect as a UFunction")));
		if (ReturnMapFunction == nullptr)
		{
			return;
		}
		MapReturnProperty = CastField<FMapProperty>(ReturnMapFunction->GetReturnProperty());
		ASSERT_THAT(IsNotNull(MapReturnProperty, TEXT("TMap<FStruct,bool> return should reflect as FMapProperty")));
		if (MapReturnProperty == nullptr)
		{
			return;
		}
		ReturnSlot = MapReturnProperty->ContainerPtrToValuePtr<void>(StructBoolReturnInvoker.GetParamsMemory());
		ASSERT_THAT(IsNotNull(ReturnSlot, TEXT("TMap<FStruct,bool> return slot should be readable")));
		if (ReturnSlot == nullptr)
		{
			return;
		}
		FScriptMapHelper StructBoolReturnHelper(MapReturnProperty, ReturnSlot);
		ASSERT_THAT(AreEqual(2, StructBoolReturnHelper.Num(), TEXT("TMap<FStruct,bool> return should contain two entries")));
		BoolValue = true;
		ASSERT_THAT(IsTrue(GetSimpleMapValueByStructKey<FBoolProperty, bool>(*TestRunner, *MapReturnProperty, ReturnSlot,
			*KeyIDProperty, *KeyTagProperty, 341, FName(TEXT("ReturnFalse")), BoolValue)));
		ASSERT_THAT(AreEqual(false, BoolValue, TEXT("TMap<FStruct,bool> return should preserve bool values")));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("StructBoolReturnPreserved"), true,
			TEXT("TMap<FStruct,bool> return should preserve script-side Find behavior"))));

		FScriptFloatValue FloatValue = 0.0;
		FFunctionInvoker StructFloatValueInvoker(*TestRunner, Actor, TEXT("CountStructFloatValue"));
		ASSERT_THAT(IsTrue(StructFloatValueInvoker.IsValid(), TEXT("CountStructFloatValue should be invokable")));
		if (!StructFloatValueInvoker.IsValid())
		{
			return;
		}
		ASSERT_THAT(IsTrue(StructFloatValueInvoker.AddParamSlot(ParamProperty, ParamSlot),
			TEXT("CountStructFloatValue should expose TMap<FStruct,float> parameter slot")));
		MapProperty = CastField<FMapProperty>(ParamProperty);
		ASSERT_THAT(IsNotNull(MapProperty, TEXT("TMap<FStruct,float> value parameter should reflect as FMapProperty")));
		if (ParamSlot == nullptr || MapProperty == nullptr)
		{
			return;
		}
		ASSERT_THAT(IsTrue(AddStructKeySimpleValueToMap<FScriptFloatProperty, FScriptFloatValue>(*TestRunner, *MapProperty, ParamSlot,
			*KeyIDProperty, *KeyTagProperty, 500, FName(TEXT("ValueFloatA")), 501.5)));
		ASSERT_THAT(IsTrue(AddStructKeySimpleValueToMap<FScriptFloatProperty, FScriptFloatValue>(*TestRunner, *MapProperty, ParamSlot,
			*KeyIDProperty, *KeyTagProperty, 501, FName(TEXT("ValueFloatB")), 502.5)));
		ASSERT_THAT(AreEqual(2, StructFloatValueInvoker.CallAndReturn<int32>(0),
			TEXT("TMap<FStruct,float> by-value parameter should count caller-provided entries")));
		ASSERT_THAT(IsTrue(VerifyByPath<FIntProperty, int32>(*TestRunner, Actor, TEXT("StructFloatValueCount"), 2,
			TEXT("TMap<FStruct,float> by-value call should update script-side count"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("StructFloatValuePreserved"), true,
			TEXT("TMap<FStruct,float> by-value call should preserve struct key and float value"))));

		FFunctionInvoker StructFloatInInvoker(*TestRunner, Actor, TEXT("CountStructFloatIn"));
		ASSERT_THAT(IsTrue(StructFloatInInvoker.IsValid(), TEXT("CountStructFloatIn should be invokable")));
		if (!StructFloatInInvoker.IsValid())
		{
			return;
		}
		ASSERT_THAT(IsTrue(StructFloatInInvoker.AddParamSlot(ParamProperty, ParamSlot),
			TEXT("CountStructFloatIn should expose TMap<FStruct,float> const-ref parameter slot")));
		MapProperty = CastField<FMapProperty>(ParamProperty);
		ASSERT_THAT(IsNotNull(MapProperty, TEXT("TMap<FStruct,float> &in parameter should reflect as FMapProperty")));
		if (ParamSlot == nullptr || MapProperty == nullptr)
		{
			return;
		}
		ASSERT_THAT(IsTrue(AddStructKeySimpleValueToMap<FScriptFloatProperty, FScriptFloatValue>(*TestRunner, *MapProperty, ParamSlot,
			*KeyIDProperty, *KeyTagProperty, 510, FName(TEXT("InFloatA")), 511.5)));
		ASSERT_THAT(IsTrue(AddStructKeySimpleValueToMap<FScriptFloatProperty, FScriptFloatValue>(*TestRunner, *MapProperty, ParamSlot,
			*KeyIDProperty, *KeyTagProperty, 511, FName(TEXT("InFloatB")), 512.5)));
		ASSERT_THAT(AreEqual(2, StructFloatInInvoker.CallAndReturn<int32>(0),
			TEXT("TMap<FStruct,float> const-ref parameter should count caller-provided entries")));
		ASSERT_THAT(IsTrue(VerifyByPath<FIntProperty, int32>(*TestRunner, Actor, TEXT("StructFloatInCount"), 2,
			TEXT("TMap<FStruct,float> const-ref call should update script-side count"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("StructFloatInPreserved"), true,
			TEXT("TMap<FStruct,float> const-ref call should preserve struct key and float value"))));

		FFunctionInvoker StructFloatOutInvoker(*TestRunner, Actor, TEXT("FillStructFloatOut"));
		ASSERT_THAT(IsTrue(StructFloatOutInvoker.IsValid(), TEXT("FillStructFloatOut should be invokable")));
		if (!StructFloatOutInvoker.IsValid())
		{
			return;
		}
		ASSERT_THAT(IsTrue(StructFloatOutInvoker.AddParamSlot(ParamProperty, ParamSlot),
			TEXT("FillStructFloatOut should expose TMap<FStruct,float> out parameter slot")));
		MapProperty = CastField<FMapProperty>(ParamProperty);
		ASSERT_THAT(IsNotNull(MapProperty, TEXT("TMap<FStruct,float> &out parameter should reflect as FMapProperty")));
		if (ParamSlot == nullptr || MapProperty == nullptr)
		{
			return;
		}
		ASSERT_THAT(IsTrue(StructFloatOutInvoker.Call(), TEXT("FillStructFloatOut should execute through reflection")));
		FScriptMapHelper StructFloatOutHelper(MapProperty, ParamSlot);
		ASSERT_THAT(AreEqual(2, StructFloatOutHelper.Num(), TEXT("TMap<FStruct,float> &out should write two entries")));
		ASSERT_THAT(IsTrue(GetSimpleMapValueByStructKey<FScriptFloatProperty, FScriptFloatValue>(*TestRunner, *MapProperty, ParamSlot,
			*KeyIDProperty, *KeyTagProperty, 521, FName(TEXT("OutFloatB")), FloatValue)));
		ASSERT_THAT(IsNear(522.5, FloatValue, 0.0001, TEXT("TMap<FStruct,float> &out should preserve float values")));

		FFunctionInvoker StructFloatInoutInvoker(*TestRunner, Actor, TEXT("MutateStructFloatInout"));
		ASSERT_THAT(IsTrue(StructFloatInoutInvoker.IsValid(), TEXT("MutateStructFloatInout should be invokable")));
		if (!StructFloatInoutInvoker.IsValid())
		{
			return;
		}
		ASSERT_THAT(IsTrue(StructFloatInoutInvoker.AddParamSlot(ParamProperty, ParamSlot),
			TEXT("MutateStructFloatInout should expose TMap<FStruct,float> inout parameter slot")));
		MapProperty = CastField<FMapProperty>(ParamProperty);
		ASSERT_THAT(IsNotNull(MapProperty, TEXT("TMap<FStruct,float> &inout parameter should reflect as FMapProperty")));
		if (ParamSlot == nullptr || MapProperty == nullptr)
		{
			return;
		}
		ASSERT_THAT(IsTrue(AddStructKeySimpleValueToMap<FScriptFloatProperty, FScriptFloatValue>(*TestRunner, *MapProperty, ParamSlot,
			*KeyIDProperty, *KeyTagProperty, 530, FName(TEXT("InoutFloatA")), 531.5)));
		ASSERT_THAT(IsTrue(StructFloatInoutInvoker.Call(), TEXT("MutateStructFloatInout should execute through reflection")));
		FScriptMapHelper StructFloatInoutHelper(MapProperty, ParamSlot);
		ASSERT_THAT(AreEqual(2, StructFloatInoutHelper.Num(), TEXT("TMap<FStruct,float> &inout should add one entry")));
		FloatValue = 0.0;
		ASSERT_THAT(IsTrue(GetSimpleMapValueByStructKey<FScriptFloatProperty, FScriptFloatValue>(*TestRunner, *MapProperty, ParamSlot,
			*KeyIDProperty, *KeyTagProperty, 530, FName(TEXT("InoutFloatA")), FloatValue)));
		ASSERT_THAT(IsNear(631.5, FloatValue, 0.0001, TEXT("TMap<FStruct,float> &inout should mutate existing value")));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("StructFloatInoutSawOriginal"), true,
			TEXT("TMap<FStruct,float> &inout should read caller-provided entries"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("StructFloatInoutMutated"), true,
			TEXT("TMap<FStruct,float> &inout should update script-side state"))));
		ASSERT_THAT(IsTrue(GetMapNumByPath(*TestRunner, Actor, TEXT("StructFloatInout"), Count),
			TEXT("TMap<FStruct,float> &inout storage count should be readable")));
		ASSERT_THAT(AreEqual(2, Count, TEXT("TMap<FStruct,float> &inout storage should contain two entries")));

		FFunctionInvoker StructFloatReturnInvoker(*TestRunner, Actor, TEXT("ReturnStructFloat"));
		ASSERT_THAT(IsTrue(StructFloatReturnInvoker.IsValid(), TEXT("ReturnStructFloat should be invokable")));
		if (!StructFloatReturnInvoker.IsValid())
		{
			return;
		}
		ASSERT_THAT(IsTrue(StructFloatReturnInvoker.Call(), TEXT("ReturnStructFloat should execute through reflection")));
		ReturnMapFunction = Actor->FindFunction(TEXT("ReturnStructFloat"));
		ASSERT_THAT(IsNotNull(ReturnMapFunction, TEXT("ReturnStructFloat should reflect as a UFunction")));
		if (ReturnMapFunction == nullptr)
		{
			return;
		}
		MapReturnProperty = CastField<FMapProperty>(ReturnMapFunction->GetReturnProperty());
		ASSERT_THAT(IsNotNull(MapReturnProperty, TEXT("TMap<FStruct,float> return should reflect as FMapProperty")));
		if (MapReturnProperty == nullptr)
		{
			return;
		}
		ReturnSlot = MapReturnProperty->ContainerPtrToValuePtr<void>(StructFloatReturnInvoker.GetParamsMemory());
		ASSERT_THAT(IsNotNull(ReturnSlot, TEXT("TMap<FStruct,float> return slot should be readable")));
		if (ReturnSlot == nullptr)
		{
			return;
		}
		FScriptMapHelper StructFloatReturnHelper(MapReturnProperty, ReturnSlot);
		ASSERT_THAT(AreEqual(2, StructFloatReturnHelper.Num(), TEXT("TMap<FStruct,float> return should contain two entries")));
		FloatValue = 0.0;
		ASSERT_THAT(IsTrue(GetSimpleMapValueByStructKey<FScriptFloatProperty, FScriptFloatValue>(*TestRunner, *MapReturnProperty, ReturnSlot,
			*KeyIDProperty, *KeyTagProperty, 541, FName(TEXT("ReturnFloatB")), FloatValue)));
		ASSERT_THAT(IsNear(542.5, FloatValue, 0.0001, TEXT("TMap<FStruct,float> return should preserve float values")));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("StructFloatReturnPreserved"), true,
			TEXT("TMap<FStruct,float> return should preserve script-side Find behavior"))));
	}
};

TEST_CASE("AngelscriptBind.Game.UStructMapPrimitiveParametersCoverage.UStructMapPrimitiveKeyValueParameterAndReturnMatrix", "[Game][UStructMapPrimitiveParametersCoverage]")
{
	FBindFixture_RuntimeUStructMapPrimitiveParametersCoverageTests_UStructMapPrimitiveParametersCoverage_0 FixtureInstance;
	FixtureInstance.UStructMapPrimitiveKeyValueParameterAndReturnMatrix();
}


#endif
