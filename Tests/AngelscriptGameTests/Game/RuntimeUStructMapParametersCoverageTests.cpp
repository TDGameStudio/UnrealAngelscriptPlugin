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

struct FBindFixture_RuntimeUStructMapParametersCoverageTests_UStructMapParametersCoverage_0 : ::AngelscriptBindTest::FBindTestFixtureBase
{
	using UStructMapParametersCoverage = FBindFixture_RuntimeUStructMapParametersCoverageTests_UStructMapParametersCoverage_0;

	static UClass* CompileStructMapParametersActorClass(FRuntimeLiteralFixture& Runtime, const TCHAR* File, const FString& Source, const TCHAR* Name)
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

	void UStructMapKeyValueParameterAndReturnMatrix()
	{
		FRuntimeLiteralFixture Runtime(*TestRunner);

		const FString ScriptSource =
			FString(TEXT(R"AS(
			UCLASS()
			class UCoverageStructMapParamValueObject : UObject
			{
				UPROPERTY()
				int Value = 0;
			}

			USTRUCT(BlueprintType)
			struct FMapParamKey
			{
				UPROPERTY()
				int ID = 0;

				UPROPERTY()
				FName Tag;

				bool opEquals(const FMapParamKey& Other) const
				{
					return ID == Other.ID && Tag == Other.Tag;
				}

				uint32 Hash() const
				{
					return uint32(ID * 977) + Tag.GetHash();
				}
			}

			USTRUCT(BlueprintType)
			struct FMapParamValue
			{
				UPROPERTY()
				int Score = 0;

				UPROPERTY()
				FString Label;
			}

			UCLASS()
			class ACoverageStructMapParamMatrixActor : AActor
			{
				UPROPERTY()
				int NameStructValueCount = 0;

				UPROPERTY()
				int NameStructInCount = 0;

				UPROPERTY()
				TMap<FName, FMapParamValue> NameStructInout;

				UPROPERTY()
				bool NameStructValuePreserved = false;

				UPROPERTY()
				bool NameStructInPreserved = false;

				UPROPERTY()
				bool NameStructInoutSawOriginal = false;

				UPROPERTY()
				bool NameStructInoutMutated = false;

				UPROPERTY()
				bool NameStructReturnPreserved = false;

				UPROPERTY()
				int StringStructValueCount = 0;

				UPROPERTY()
				int StringStructInCount = 0;

				UPROPERTY()
				TMap<FString, FMapParamValue> StringStructInout;

				UPROPERTY()
				bool StringStructValuePreserved = false;

				UPROPERTY()
				bool StringStructInPreserved = false;

				UPROPERTY()
				bool StringStructInoutSawOriginal = false;

				UPROPERTY()
				bool StringStructInoutMutated = false;

				UPROPERTY()
				bool StringStructReturnPreserved = false;

				UPROPERTY()
				int StructStringValueCount = 0;

				UPROPERTY()
				int StructStringInCount = 0;

				UPROPERTY()
				TMap<FMapParamKey, FString> StructStringInout;

				UPROPERTY()
				bool StructStringValuePreserved = false;

				UPROPERTY()
				bool StructStringInPreserved = false;

				UPROPERTY()
				bool StructStringInoutSawOriginal = false;

				UPROPERTY()
				bool StructStringInoutMutated = false;

				UPROPERTY()
				bool StructStringReturnPreserved = false;

				UPROPERTY()
				int StructNameValueCount = 0;

				UPROPERTY()
				int StructNameInCount = 0;

				UPROPERTY()
				TMap<FMapParamKey, FName> StructNameInout;

				UPROPERTY()
				bool StructNameValuePreserved = false;

				UPROPERTY()
				bool StructNameInPreserved = false;

				UPROPERTY()
				bool StructNameInoutSawOriginal = false;

				UPROPERTY()
				bool StructNameInoutMutated = false;

				UPROPERTY()
				bool StructNameReturnPreserved = false;

				UPROPERTY()
				int StructObjectValueCount = 0;

				UPROPERTY()
				int StructObjectInCount = 0;

				UPROPERTY()
				TMap<FMapParamKey, UCoverageStructMapParamValueObject> StructObjectInout;

				UPROPERTY()
				bool StructObjectValuePreserved = false;

				UPROPERTY()
				bool StructObjectInPreserved = false;

				UPROPERTY()
				bool StructObjectInoutSawOriginal = false;

				UPROPERTY()
				bool StructObjectInoutMutated = false;

				UPROPERTY()
				bool StructObjectReturnPreserved = false;
				)AS")) + TEXT("\n") +
			FString(TEXT(R"AS(

				FMapParamKey MakeKey(int ID, FName Tag)
				{
					FMapParamKey Key;
					Key.ID = ID;
					Key.Tag = Tag;
					return Key;
				}

				FMapParamValue MakeValue(int Score, FString Label)
				{
					FMapParamValue Value;
					Value.Score = Score;
					Value.Label = Label;
					return Value;
				}

				UCoverageStructMapParamValueObject MakeObject(int Value)
				{
					UCoverageStructMapParamValueObject Object = Cast<UCoverageStructMapParamValueObject>(NewObject(this, UCoverageStructMapParamValueObject::StaticClass()));
					Object.Value = Value;
					return Object;
				}

				UFUNCTION(BlueprintCallable)
				int CountNameStructValue(TMap<FName, FMapParamValue> Items)
				{
					NameStructValueCount = Items.Num();
					FMapParamValue Found;
					NameStructValuePreserved =
						Items.Find(FName("ValueB"), Found)
						&& Found.Score == 102
						&& Found.Label == "NameValueB";
					return NameStructValueCount;
				}

				UFUNCTION(BlueprintCallable)
				int CountNameStructIn(const TMap<FName, FMapParamValue>& Items)
				{
					NameStructInCount = Items.Num();
					FMapParamValue Found;
					NameStructInPreserved =
						Items.Find(FName("InB"), Found)
						&& Found.Score == 112
						&& Found.Label == "NameInB";
					return NameStructInCount;
				}

				UFUNCTION(BlueprintCallable)
				void FillNameStructOut(TMap<FName, FMapParamValue>& Items)
				{
					Items.Add(FName("OutA"), MakeValue(121, "NameOutA"));
					Items.Add(FName("OutB"), MakeValue(122, "NameOutB"));
				}

				UFUNCTION(BlueprintCallable)
				void MutateNameStructInout(TMap<FName, FMapParamValue>& Items)
				{
					FMapParamValue Found;
					NameStructInoutSawOriginal =
						Items.Find(FName("InoutA"), Found)
						&& Found.Score == 131
						&& Found.Label == "NameInoutA";
					Items.Add(FName("InoutA"), MakeValue(231, "NameInoutMutated"));
					Items.Add(FName("InoutB"), MakeValue(232, "NameInoutAdded"));
					NameStructInout = Items;

					FMapParamValue Mutated;
					NameStructInoutMutated =
						Items.Find(FName("InoutA"), Mutated)
						&& Mutated.Score == 231
						&& Mutated.Label == "NameInoutMutated";
				}

				UFUNCTION(BlueprintCallable)
				TMap<FName, FMapParamValue> ReturnNameStruct()
				{
					TMap<FName, FMapParamValue> Items;
					Items.Add(FName("ReturnA"), MakeValue(141, "NameReturnA"));
					Items.Add(FName("ReturnB"), MakeValue(142, "NameReturnB"));

					FMapParamValue Found;
					NameStructReturnPreserved =
						Items.Find(FName("ReturnB"), Found)
						&& Found.Score == 142
						&& Found.Label == "NameReturnB";
					return Items;
				}
				)AS")) + TEXT("\n") +
			FString(TEXT(R"AS(

				UFUNCTION(BlueprintCallable)
				int CountStringStructValue(TMap<FString, FMapParamValue> Items)
				{
					StringStructValueCount = Items.Num();
					FMapParamValue Found;
					StringStructValuePreserved =
						Items.Find("ValueB", Found)
						&& Found.Score == 202
						&& Found.Label == "StringValueB";
					return StringStructValueCount;
				}

				UFUNCTION(BlueprintCallable)
				int CountStringStructIn(const TMap<FString, FMapParamValue>& Items)
				{
					StringStructInCount = Items.Num();
					FMapParamValue Found;
					StringStructInPreserved =
						Items.Find("InB", Found)
						&& Found.Score == 212
						&& Found.Label == "StringInB";
					return StringStructInCount;
				}

				UFUNCTION(BlueprintCallable)
				void FillStringStructOut(TMap<FString, FMapParamValue>& Items)
				{
					Items.Add("OutA", MakeValue(221, "StringOutA"));
					Items.Add("OutB", MakeValue(222, "StringOutB"));
				}

				UFUNCTION(BlueprintCallable)
				void MutateStringStructInout(TMap<FString, FMapParamValue>& Items)
				{
					FMapParamValue Found;
					StringStructInoutSawOriginal =
						Items.Find("InoutA", Found)
						&& Found.Score == 231
						&& Found.Label == "StringInoutA";
					Items.Add("InoutA", MakeValue(331, "StringInoutMutated"));
					Items.Add("InoutB", MakeValue(332, "StringInoutAdded"));
					StringStructInout = Items;

					FMapParamValue Mutated;
					StringStructInoutMutated =
						Items.Find("InoutA", Mutated)
						&& Mutated.Score == 331
						&& Mutated.Label == "StringInoutMutated";
				}

				UFUNCTION(BlueprintCallable)
				TMap<FString, FMapParamValue> ReturnStringStruct()
				{
					TMap<FString, FMapParamValue> Items;
					Items.Add("ReturnA", MakeValue(241, "StringReturnA"));
					Items.Add("ReturnB", MakeValue(242, "StringReturnB"));

					FMapParamValue Found;
					StringStructReturnPreserved =
						Items.Find("ReturnB", Found)
						&& Found.Score == 242
						&& Found.Label == "StringReturnB";
					return Items;
				}

				UFUNCTION(BlueprintCallable)
				int CountStructStringValue(TMap<FMapParamKey, FString> Items)
				{
					StructStringValueCount = Items.Num();
					FString Found;
					StructStringValuePreserved =
						Items.Find(MakeKey(301, FName("ValueB")), Found)
						&& Found == "StructStringValueB";
					return StructStringValueCount;
				}

				UFUNCTION(BlueprintCallable)
				int CountStructStringIn(const TMap<FMapParamKey, FString>& Items)
				{
					StructStringInCount = Items.Num();
					FString Found;
					StructStringInPreserved =
						Items.Find(MakeKey(311, FName("InB")), Found)
						&& Found == "StructStringInB";
					return StructStringInCount;
				}

				UFUNCTION(BlueprintCallable)
				void FillStructStringOut(TMap<FMapParamKey, FString>& Items)
				{
					Items.Add(MakeKey(320, FName("OutA")), "StructStringOutA");
					Items.Add(MakeKey(321, FName("OutB")), "StructStringOutB");
				}

				UFUNCTION(BlueprintCallable)
				void MutateStructStringInout(TMap<FMapParamKey, FString>& Items)
				{
					FMapParamKey Existing = MakeKey(330, FName("InoutA"));
					FString Found;
					StructStringInoutSawOriginal =
						Items.Find(Existing, Found)
						&& Found == "StructStringInoutA";
					Items.Add(Existing, "StructStringInoutMutated");
					Items.Add(MakeKey(331, FName("InoutB")), "StructStringInoutAdded");
					StructStringInout = Items;

					FString Mutated;
					StructStringInoutMutated =
						Items.Find(Existing, Mutated)
						&& Mutated == "StructStringInoutMutated";
				}

				UFUNCTION(BlueprintCallable)
				TMap<FMapParamKey, FString> ReturnStructString()
				{
					TMap<FMapParamKey, FString> Items;
					Items.Add(MakeKey(340, FName("ReturnA")), "StructStringReturnA");
					Items.Add(MakeKey(341, FName("ReturnB")), "StructStringReturnB");

					FString Found;
					StructStringReturnPreserved =
						Items.Find(MakeKey(341, FName("ReturnB")), Found)
						&& Found == "StructStringReturnB";
					return Items;
				}
				)AS")) + TEXT("\n") +
			FString(TEXT(R"AS(

				UFUNCTION(BlueprintCallable)
				int CountStructNameValue(TMap<FMapParamKey, FName> Items)
				{
					StructNameValueCount = Items.Num();
					FName Found;
					StructNameValuePreserved =
						Items.Find(MakeKey(401, FName("ValueB")), Found)
						&& Found == FName("StructNameValueB");
					return StructNameValueCount;
				}

				UFUNCTION(BlueprintCallable)
				int CountStructNameIn(const TMap<FMapParamKey, FName>& Items)
				{
					StructNameInCount = Items.Num();
					FName Found;
					StructNameInPreserved =
						Items.Find(MakeKey(411, FName("InB")), Found)
						&& Found == FName("StructNameInB");
					return StructNameInCount;
				}

				UFUNCTION(BlueprintCallable)
				void FillStructNameOut(TMap<FMapParamKey, FName>& Items)
				{
					Items.Add(MakeKey(420, FName("OutA")), FName("StructNameOutA"));
					Items.Add(MakeKey(421, FName("OutB")), FName("StructNameOutB"));
				}

				UFUNCTION(BlueprintCallable)
				void MutateStructNameInout(TMap<FMapParamKey, FName>& Items)
				{
					FMapParamKey Existing = MakeKey(430, FName("InoutA"));
					FName Found;
					StructNameInoutSawOriginal =
						Items.Find(Existing, Found)
						&& Found == FName("StructNameInoutA");
					Items.Add(Existing, FName("StructNameInoutMutated"));
					Items.Add(MakeKey(431, FName("InoutB")), FName("StructNameInoutAdded"));
					StructNameInout = Items;

					FName Mutated;
					StructNameInoutMutated =
						Items.Find(Existing, Mutated)
						&& Mutated == FName("StructNameInoutMutated");
				}

				UFUNCTION(BlueprintCallable)
				TMap<FMapParamKey, FName> ReturnStructName()
				{
					TMap<FMapParamKey, FName> Items;
					Items.Add(MakeKey(440, FName("ReturnA")), FName("StructNameReturnA"));
					Items.Add(MakeKey(441, FName("ReturnB")), FName("StructNameReturnB"));

					FName Found;
					StructNameReturnPreserved =
						Items.Find(MakeKey(441, FName("ReturnB")), Found)
						&& Found == FName("StructNameReturnB");
					return Items;
				}
				)AS")) + TEXT("\n") +
			FString(TEXT(R"AS(

				UFUNCTION(BlueprintCallable)
				int CountStructObjectValue(TMap<FMapParamKey, UCoverageStructMapParamValueObject> Items)
				{
					StructObjectValueCount = Items.Num();
					UCoverageStructMapParamValueObject Found = nullptr;
					StructObjectValuePreserved =
						Items.Find(MakeKey(501, FName("ValueB")), Found)
						&& Found != nullptr
						&& Found.Value == 502;
					return StructObjectValueCount;
				}

				UFUNCTION(BlueprintCallable)
				int CountStructObjectIn(const TMap<FMapParamKey, UCoverageStructMapParamValueObject>& Items)
				{
					StructObjectInCount = Items.Num();
					UCoverageStructMapParamValueObject Found = nullptr;
					StructObjectInPreserved =
						Items.Find(MakeKey(511, FName("InB")), Found)
						&& Found != nullptr
						&& Found.Value == 512;
					return StructObjectInCount;
				}

				UFUNCTION(BlueprintCallable)
				void FillStructObjectOut(TMap<FMapParamKey, UCoverageStructMapParamValueObject>& Items)
				{
					Items.Add(MakeKey(520, FName("OutA")), MakeObject(521));
					Items.Add(MakeKey(521, FName("OutB")), MakeObject(522));
				}

				UFUNCTION(BlueprintCallable)
				void MutateStructObjectInout(TMap<FMapParamKey, UCoverageStructMapParamValueObject>& Items)
				{
					FMapParamKey Existing = MakeKey(530, FName("InoutA"));
					UCoverageStructMapParamValueObject Found = nullptr;
					StructObjectInoutSawOriginal =
						Items.Find(Existing, Found)
						&& Found != nullptr
						&& Found.Value == 531;
					Items.Add(Existing, MakeObject(631));
					Items.Add(MakeKey(531, FName("InoutB")), MakeObject(632));
					StructObjectInout = Items;

					UCoverageStructMapParamValueObject Mutated = nullptr;
					StructObjectInoutMutated =
						Items.Find(Existing, Mutated)
						&& Mutated != nullptr
						&& Mutated.Value == 631;
				}

				UFUNCTION(BlueprintCallable)
				TMap<FMapParamKey, UCoverageStructMapParamValueObject> ReturnStructObject()
				{
					TMap<FMapParamKey, UCoverageStructMapParamValueObject> Items;
					Items.Add(MakeKey(540, FName("ReturnA")), MakeObject(541));
					Items.Add(MakeKey(541, FName("ReturnB")), MakeObject(542));

					UCoverageStructMapParamValueObject Found = nullptr;
					StructObjectReturnPreserved =
						Items.Find(MakeKey(541, FName("ReturnB")), Found)
						&& Found != nullptr
						&& Found.Value == 542;
					return Items;
				}
			}
			)AS"));

		UClass* ScriptClass = CompileStructMapParametersActorClass(Runtime, TEXT("ASCoverageUStructMapKeyValueParameterAndReturnMatrix.as"), ScriptSource, TEXT("ACoverageStructMapParamMatrixActor"));
		ASSERT_THAT(IsNotNull(ScriptClass, TEXT("UStruct map key/value parameter matrix actor should compile")));
		if (ScriptClass == nullptr)
		{
			return;
		}

		UClass* ValueObjectClass = Runtime.CompiledOwner->FindScriptClass(TEXT("UCoverageStructMapParamValueObject"));
		ASSERT_THAT(IsNotNull(ValueObjectClass, TEXT("UStruct map value object class should be generated")));
		if (ValueObjectClass == nullptr)
		{
			return;
		}

		FActorTestSpawner Spawner;
		Spawner.InitializeGameSubsystems();
		ASSERT_THAT(IsTrue(ScriptClass->IsChildOf(AActor::StaticClass())));
		AActor* Actor = &Spawner.SpawnActorAt<AActor>(FVector::ZeroVector, FRotator::ZeroRotator, FActorSpawnParameters(), ScriptClass);
		ASSERT_THAT(IsNotNull(Actor, TEXT("UStruct map key/value parameter matrix actor should spawn")));
		if (Actor == nullptr)
		{
			return;
		}

		FMapProperty* NameStructStorageProperty = FindFProperty<FMapProperty>(ScriptClass, TEXT("NameStructInout"));
		FMapProperty* StringStructStorageProperty = FindFProperty<FMapProperty>(ScriptClass, TEXT("StringStructInout"));
		FMapProperty* StructStringStorageProperty = FindFProperty<FMapProperty>(ScriptClass, TEXT("StructStringInout"));
		FMapProperty* StructNameStorageProperty = FindFProperty<FMapProperty>(ScriptClass, TEXT("StructNameInout"));
		FMapProperty* StructObjectStorageProperty = FindFProperty<FMapProperty>(ScriptClass, TEXT("StructObjectInout"));
		ASSERT_THAT(IsNotNull(NameStructStorageProperty, TEXT("TMap<FName,FStruct> inout storage should reflect")));
		ASSERT_THAT(IsNotNull(StringStructStorageProperty, TEXT("TMap<FString,FStruct> inout storage should reflect")));
		ASSERT_THAT(IsNotNull(StructStringStorageProperty, TEXT("TMap<FStruct,FString> inout storage should reflect")));
		ASSERT_THAT(IsNotNull(StructNameStorageProperty, TEXT("TMap<FStruct,FName> inout storage should reflect")));
		ASSERT_THAT(IsNotNull(StructObjectStorageProperty, TEXT("TMap<FStruct,UObject> inout storage should reflect")));
		if (NameStructStorageProperty == nullptr || StringStructStorageProperty == nullptr || StructStringStorageProperty == nullptr
			|| StructNameStorageProperty == nullptr || StructObjectStorageProperty == nullptr)
		{
			return;
		}

		FStructProperty* NameStructValueProperty = CastField<FStructProperty>(NameStructStorageProperty->ValueProp);
		FStructProperty* StringStructValueProperty = CastField<FStructProperty>(StringStructStorageProperty->ValueProp);
		FStructProperty* StructStringKeyProperty = CastField<FStructProperty>(StructStringStorageProperty->KeyProp);
		FStructProperty* StructNameKeyProperty = CastField<FStructProperty>(StructNameStorageProperty->KeyProp);
		FStructProperty* StructObjectKeyProperty = CastField<FStructProperty>(StructObjectStorageProperty->KeyProp);
		ASSERT_THAT(IsNotNull(CastField<FNameProperty>(NameStructStorageProperty->KeyProp),
			TEXT("TMap<FName,FStruct> key should reflect as FNameProperty")));
		ASSERT_THAT(IsNotNull(NameStructValueProperty, TEXT("TMap<FName,FStruct> value should expose the AS value struct")));
		ASSERT_THAT(IsNotNull(CastField<FStrProperty>(StringStructStorageProperty->KeyProp),
			TEXT("TMap<FString,FStruct> key should reflect as FStrProperty")));
		ASSERT_THAT(IsNotNull(StringStructValueProperty, TEXT("TMap<FString,FStruct> value should expose the AS value struct")));
		ASSERT_THAT(IsNotNull(StructStringKeyProperty, TEXT("TMap<FStruct,FString> key should expose the AS key struct")));
		ASSERT_THAT(IsNotNull(CastField<FStrProperty>(StructStringStorageProperty->ValueProp),
			TEXT("TMap<FStruct,FString> value should reflect as FStrProperty")));
		ASSERT_THAT(IsNotNull(StructNameKeyProperty, TEXT("TMap<FStruct,FName> key should expose the AS key struct")));
		ASSERT_THAT(IsNotNull(CastField<FNameProperty>(StructNameStorageProperty->ValueProp),
			TEXT("TMap<FStruct,FName> value should reflect as FNameProperty")));
		ASSERT_THAT(IsNotNull(StructObjectKeyProperty, TEXT("TMap<FStruct,UObject> key should expose the AS key struct")));
		ASSERT_THAT(IsNotNull(CastField<FObjectProperty>(StructObjectStorageProperty->ValueProp),
			TEXT("TMap<FStruct,UObject> value should reflect as FObjectProperty")));
		if (NameStructValueProperty == nullptr || NameStructValueProperty->Struct == nullptr
			|| StringStructValueProperty == nullptr || StringStructValueProperty->Struct == nullptr
			|| StructStringKeyProperty == nullptr || StructStringKeyProperty->Struct == nullptr
			|| StructNameKeyProperty == nullptr || StructNameKeyProperty->Struct == nullptr
			|| StructObjectKeyProperty == nullptr || StructObjectKeyProperty->Struct == nullptr)
		{
			return;
		}
		ASSERT_THAT(AreEqual(NameStructValueProperty->Struct, StringStructValueProperty->Struct,
			TEXT("TMap<FName,FStruct> and TMap<FString,FStruct> should reuse the same value UScriptStruct")));
		ASSERT_THAT(AreEqual(StructStringKeyProperty->Struct, StructNameKeyProperty->Struct,
			TEXT("TMap<FStruct,FString> and TMap<FStruct,FName> should reuse the same key UScriptStruct")));
		ASSERT_THAT(AreEqual(StructStringKeyProperty->Struct, StructObjectKeyProperty->Struct,
			TEXT("TMap<FStruct,FString> and TMap<FStruct,UObject> should reuse the same key UScriptStruct")));

		FIntProperty* ValueScoreProperty = FindFProperty<FIntProperty>(NameStructValueProperty->Struct, TEXT("Score"));
		FStrProperty* ValueLabelProperty = FindFProperty<FStrProperty>(NameStructValueProperty->Struct, TEXT("Label"));
		FIntProperty* KeyIDProperty = FindFProperty<FIntProperty>(StructStringKeyProperty->Struct, TEXT("ID"));
		FNameProperty* KeyTagProperty = FindFProperty<FNameProperty>(StructStringKeyProperty->Struct, TEXT("Tag"));
		ASSERT_THAT(IsNotNull(ValueScoreProperty, TEXT("Map value struct should expose Score")));
		ASSERT_THAT(IsNotNull(ValueLabelProperty, TEXT("Map value struct should expose Label")));
		ASSERT_THAT(IsNotNull(KeyIDProperty, TEXT("Map key struct should expose ID")));
		ASSERT_THAT(IsNotNull(KeyTagProperty, TEXT("Map key struct should expose Tag")));
		if (ValueScoreProperty == nullptr || ValueLabelProperty == nullptr || KeyIDProperty == nullptr || KeyTagProperty == nullptr)
		{
			return;
		}

		FProperty* ParamProperty = nullptr;
		void* ParamSlot = nullptr;

		FFunctionInvoker NameValueInvoker(*TestRunner, Actor, TEXT("CountNameStructValue"));
		ASSERT_THAT(IsTrue(NameValueInvoker.IsValid(), TEXT("CountNameStructValue should be invokable")));
		if (!NameValueInvoker.IsValid())
		{
			return;
		}
		ASSERT_THAT(IsTrue(NameValueInvoker.AddParamSlot(ParamProperty, ParamSlot),
			TEXT("CountNameStructValue should expose TMap<FName,FStruct> parameter slot")));
		FMapProperty* MapProperty = CastField<FMapProperty>(ParamProperty);
		ASSERT_THAT(IsNotNull(MapProperty, TEXT("TMap<FName,FStruct> value parameter should reflect as FMapProperty")));
		if (ParamSlot == nullptr || MapProperty == nullptr)
		{
			return;
		}
		ASSERT_THAT(IsTrue(AddSimpleKeyStructValueToMap<FNameProperty, FName>(*TestRunner, *MapProperty, ParamSlot,
			FName(TEXT("ValueA")), *ValueScoreProperty, *ValueLabelProperty, 101, FString(TEXT("NameValueA")))));
		ASSERT_THAT(IsTrue(AddSimpleKeyStructValueToMap<FNameProperty, FName>(*TestRunner, *MapProperty, ParamSlot,
			FName(TEXT("ValueB")), *ValueScoreProperty, *ValueLabelProperty, 102, FString(TEXT("NameValueB")))));
		ASSERT_THAT(AreEqual(2, NameValueInvoker.CallAndReturn<int32>(0),
			TEXT("TMap<FName,FStruct> by-value parameter should count caller-provided entries")));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("NameStructValuePreserved"), true,
			TEXT("TMap<FName,FStruct> by-value call should preserve simple key and struct value"))));

		FFunctionInvoker NameInInvoker(*TestRunner, Actor, TEXT("CountNameStructIn"));
		ASSERT_THAT(IsTrue(NameInInvoker.IsValid(), TEXT("CountNameStructIn should be invokable")));
		if (!NameInInvoker.IsValid())
		{
			return;
		}
		ASSERT_THAT(IsTrue(NameInInvoker.AddParamSlot(ParamProperty, ParamSlot),
			TEXT("CountNameStructIn should expose TMap<FName,FStruct> const-ref parameter slot")));
		MapProperty = CastField<FMapProperty>(ParamProperty);
		ASSERT_THAT(IsNotNull(MapProperty, TEXT("TMap<FName,FStruct> &in parameter should reflect as FMapProperty")));
		if (ParamSlot == nullptr || MapProperty == nullptr)
		{
			return;
		}
		ASSERT_THAT(IsTrue(AddSimpleKeyStructValueToMap<FNameProperty, FName>(*TestRunner, *MapProperty, ParamSlot,
			FName(TEXT("InA")), *ValueScoreProperty, *ValueLabelProperty, 111, FString(TEXT("NameInA")))));
		ASSERT_THAT(IsTrue(AddSimpleKeyStructValueToMap<FNameProperty, FName>(*TestRunner, *MapProperty, ParamSlot,
			FName(TEXT("InB")), *ValueScoreProperty, *ValueLabelProperty, 112, FString(TEXT("NameInB")))));
		ASSERT_THAT(AreEqual(2, NameInInvoker.CallAndReturn<int32>(0),
			TEXT("TMap<FName,FStruct> const-ref parameter should count caller-provided entries")));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("NameStructInPreserved"), true,
			TEXT("TMap<FName,FStruct> const-ref call should preserve simple key and struct value"))));

		FIntProperty* ObjectValueProperty = FindFProperty<FIntProperty>(ValueObjectClass, TEXT("Value"));
		ASSERT_THAT(IsNotNull(ObjectValueProperty, TEXT("Map value object should expose Value")));
		if (ObjectValueProperty == nullptr)
		{
			return;
		}

		auto MakeObjectValue = [ValueObjectClass, ObjectValueProperty](int32 Value) -> UObject*
		{
			UObject* Object = NewObject<UObject>(GetTransientPackage(), ValueObjectClass, NAME_None, RF_Transient);
			if (Object != nullptr)
			{
				ObjectValueProperty->SetPropertyValue_InContainer(Object, Value);
			}
			return Object;
		};

		int32 Count = 0;
		const FStructProperty* StructValueProperty = nullptr;
		const void* StructValueAddress = nullptr;
		FString StringValue;
		FName NameValue;
		UObject* ObjectValue = nullptr;

		FFunctionInvoker NameOutInvoker(*TestRunner, Actor, TEXT("FillNameStructOut"));
		ASSERT_THAT(IsTrue(NameOutInvoker.IsValid(), TEXT("FillNameStructOut should be invokable")));
		if (!NameOutInvoker.IsValid())
		{
			return;
		}
		ASSERT_THAT(IsTrue(NameOutInvoker.AddParamSlot(ParamProperty, ParamSlot),
			TEXT("FillNameStructOut should expose TMap<FName,FStruct> out parameter slot")));
		MapProperty = CastField<FMapProperty>(ParamProperty);
		ASSERT_THAT(IsNotNull(MapProperty, TEXT("TMap<FName,FStruct> &out parameter should reflect as FMapProperty")));
		if (ParamSlot == nullptr || MapProperty == nullptr)
		{
			return;
		}
		ASSERT_THAT(IsTrue(NameOutInvoker.Call(), TEXT("FillNameStructOut should execute through reflection")));
		FScriptMapHelper NameOutHelper(MapProperty, ParamSlot);
		ASSERT_THAT(AreEqual(2, NameOutHelper.Num(), TEXT("TMap<FName,FStruct> &out should write two entries")));
		ASSERT_THAT(IsTrue(GetSimpleKeyStructMapValue<FNameProperty, FName>(
			*TestRunner, *MapProperty, ParamSlot, FName(TEXT("OutB")), StructValueProperty, StructValueAddress)));
		if (StructValueProperty == nullptr || StructValueAddress == nullptr)
		{
			return;
		}
		ASSERT_THAT(IsTrue(ExpectStructScoreLabelFields(*TestRunner, *ValueScoreProperty, *ValueLabelProperty, StructValueAddress,
			122, FString(TEXT("NameOutB")), TEXT("TMap<FName,FStruct> &out value"))));

		FFunctionInvoker NameInoutInvoker(*TestRunner, Actor, TEXT("MutateNameStructInout"));
		ASSERT_THAT(IsTrue(NameInoutInvoker.IsValid(), TEXT("MutateNameStructInout should be invokable")));
		if (!NameInoutInvoker.IsValid())
		{
			return;
		}
		ASSERT_THAT(IsTrue(NameInoutInvoker.AddParamSlot(ParamProperty, ParamSlot),
			TEXT("MutateNameStructInout should expose TMap<FName,FStruct> inout parameter slot")));
		MapProperty = CastField<FMapProperty>(ParamProperty);
		ASSERT_THAT(IsNotNull(MapProperty, TEXT("TMap<FName,FStruct> &inout parameter should reflect as FMapProperty")));
		if (ParamSlot == nullptr || MapProperty == nullptr)
		{
			return;
		}
		ASSERT_THAT(IsTrue(AddSimpleKeyStructValueToMap<FNameProperty, FName>(*TestRunner, *MapProperty, ParamSlot,
			FName(TEXT("InoutA")), *ValueScoreProperty, *ValueLabelProperty, 131, FString(TEXT("NameInoutA")))));
		ASSERT_THAT(IsTrue(NameInoutInvoker.Call(), TEXT("MutateNameStructInout should execute through reflection")));
		FScriptMapHelper NameInoutHelper(MapProperty, ParamSlot);
		ASSERT_THAT(AreEqual(2, NameInoutHelper.Num(), TEXT("TMap<FName,FStruct> &inout should add one entry")));
		StructValueProperty = nullptr;
		StructValueAddress = nullptr;
		ASSERT_THAT(IsTrue(GetSimpleKeyStructMapValue<FNameProperty, FName>(
			*TestRunner, *MapProperty, ParamSlot, FName(TEXT("InoutA")), StructValueProperty, StructValueAddress)));
		if (StructValueProperty == nullptr || StructValueAddress == nullptr)
		{
			return;
		}
		ASSERT_THAT(IsTrue(ExpectStructScoreLabelFields(*TestRunner, *ValueScoreProperty, *ValueLabelProperty, StructValueAddress,
			231, FString(TEXT("NameInoutMutated")), TEXT("TMap<FName,FStruct> &inout mutated value"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("NameStructInoutSawOriginal"), true,
			TEXT("TMap<FName,FStruct> &inout should read caller-provided entries"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("NameStructInoutMutated"), true,
			TEXT("TMap<FName,FStruct> &inout should update script-side state"))));
		ASSERT_THAT(IsTrue(GetMapNumByPath(*TestRunner, Actor, TEXT("NameStructInout"), Count),
			TEXT("TMap<FName,FStruct> &inout storage count should be readable")));
		ASSERT_THAT(AreEqual(2, Count, TEXT("TMap<FName,FStruct> &inout storage should contain two entries")));

		FFunctionInvoker NameReturnInvoker(*TestRunner, Actor, TEXT("ReturnNameStruct"));
		ASSERT_THAT(IsTrue(NameReturnInvoker.IsValid(), TEXT("ReturnNameStruct should be invokable")));
		if (!NameReturnInvoker.IsValid())
		{
			return;
		}
		ASSERT_THAT(IsTrue(NameReturnInvoker.Call(), TEXT("ReturnNameStruct should execute through reflection")));
		UFunction* ReturnMapFunction = Actor->FindFunction(TEXT("ReturnNameStruct"));
		ASSERT_THAT(IsNotNull(ReturnMapFunction, TEXT("ReturnNameStruct should reflect as a UFunction")));
		if (ReturnMapFunction == nullptr)
		{
			return;
		}
		FMapProperty* MapReturnProperty = CastField<FMapProperty>(ReturnMapFunction->GetReturnProperty());
		ASSERT_THAT(IsNotNull(MapReturnProperty, TEXT("TMap<FName,FStruct> return should reflect as FMapProperty")));
		if (MapReturnProperty == nullptr)
		{
			return;
		}
		void* ReturnSlot = MapReturnProperty->ContainerPtrToValuePtr<void>(NameReturnInvoker.GetParamsMemory());
		ASSERT_THAT(IsNotNull(ReturnSlot, TEXT("TMap<FName,FStruct> return slot should be readable")));
		if (ReturnSlot == nullptr)
		{
			return;
		}
		FScriptMapHelper NameReturnHelper(MapReturnProperty, ReturnSlot);
		ASSERT_THAT(AreEqual(2, NameReturnHelper.Num(), TEXT("TMap<FName,FStruct> return should contain two entries")));
		StructValueProperty = nullptr;
		StructValueAddress = nullptr;
		ASSERT_THAT(IsTrue(GetSimpleKeyStructMapValue<FNameProperty, FName>(
			*TestRunner, *MapReturnProperty, ReturnSlot, FName(TEXT("ReturnB")), StructValueProperty, StructValueAddress)));
		if (StructValueProperty == nullptr || StructValueAddress == nullptr)
		{
			return;
		}
		ASSERT_THAT(IsTrue(ExpectStructScoreLabelFields(*TestRunner, *ValueScoreProperty, *ValueLabelProperty, StructValueAddress,
			142, FString(TEXT("NameReturnB")), TEXT("TMap<FName,FStruct> return value"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("NameStructReturnPreserved"), true,
			TEXT("TMap<FName,FStruct> return should preserve script-side Find behavior"))));

		FFunctionInvoker StringValueInvoker(*TestRunner, Actor, TEXT("CountStringStructValue"));
		ASSERT_THAT(IsTrue(StringValueInvoker.IsValid(), TEXT("CountStringStructValue should be invokable")));
		if (!StringValueInvoker.IsValid())
		{
			return;
		}
		ASSERT_THAT(IsTrue(StringValueInvoker.AddParamSlot(ParamProperty, ParamSlot),
			TEXT("CountStringStructValue should expose TMap<FString,FStruct> parameter slot")));
		MapProperty = CastField<FMapProperty>(ParamProperty);
		ASSERT_THAT(IsNotNull(MapProperty, TEXT("TMap<FString,FStruct> value parameter should reflect as FMapProperty")));
		if (ParamSlot == nullptr || MapProperty == nullptr)
		{
			return;
		}
		ASSERT_THAT(IsTrue(AddSimpleKeyStructValueToMap<FStrProperty, FString>(*TestRunner, *MapProperty, ParamSlot,
			FString(TEXT("ValueA")), *ValueScoreProperty, *ValueLabelProperty, 201, FString(TEXT("StringValueA")))));
		ASSERT_THAT(IsTrue(AddSimpleKeyStructValueToMap<FStrProperty, FString>(*TestRunner, *MapProperty, ParamSlot,
			FString(TEXT("ValueB")), *ValueScoreProperty, *ValueLabelProperty, 202, FString(TEXT("StringValueB")))));
		ASSERT_THAT(AreEqual(2, StringValueInvoker.CallAndReturn<int32>(0),
			TEXT("TMap<FString,FStruct> by-value parameter should count caller-provided entries")));
		ASSERT_THAT(IsTrue(VerifyByPath<FIntProperty, int32>(*TestRunner, Actor, TEXT("StringStructValueCount"), 2,
			TEXT("TMap<FString,FStruct> by-value call should update script-side count"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("StringStructValuePreserved"), true,
			TEXT("TMap<FString,FStruct> by-value call should preserve simple key and struct value"))));

		FFunctionInvoker StringInInvoker(*TestRunner, Actor, TEXT("CountStringStructIn"));
		ASSERT_THAT(IsTrue(StringInInvoker.IsValid(), TEXT("CountStringStructIn should be invokable")));
		if (!StringInInvoker.IsValid())
		{
			return;
		}
		ASSERT_THAT(IsTrue(StringInInvoker.AddParamSlot(ParamProperty, ParamSlot),
			TEXT("CountStringStructIn should expose TMap<FString,FStruct> const-ref parameter slot")));
		MapProperty = CastField<FMapProperty>(ParamProperty);
		ASSERT_THAT(IsNotNull(MapProperty, TEXT("TMap<FString,FStruct> &in parameter should reflect as FMapProperty")));
		if (ParamSlot == nullptr || MapProperty == nullptr)
		{
			return;
		}
		ASSERT_THAT(IsTrue(AddSimpleKeyStructValueToMap<FStrProperty, FString>(*TestRunner, *MapProperty, ParamSlot,
			FString(TEXT("InA")), *ValueScoreProperty, *ValueLabelProperty, 211, FString(TEXT("StringInA")))));
		ASSERT_THAT(IsTrue(AddSimpleKeyStructValueToMap<FStrProperty, FString>(*TestRunner, *MapProperty, ParamSlot,
			FString(TEXT("InB")), *ValueScoreProperty, *ValueLabelProperty, 212, FString(TEXT("StringInB")))));
		ASSERT_THAT(AreEqual(2, StringInInvoker.CallAndReturn<int32>(0),
			TEXT("TMap<FString,FStruct> const-ref parameter should count caller-provided entries")));
		ASSERT_THAT(IsTrue(VerifyByPath<FIntProperty, int32>(*TestRunner, Actor, TEXT("StringStructInCount"), 2,
			TEXT("TMap<FString,FStruct> const-ref call should update script-side count"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("StringStructInPreserved"), true,
			TEXT("TMap<FString,FStruct> const-ref call should preserve simple key and struct value"))));

		FFunctionInvoker StringOutInvoker(*TestRunner, Actor, TEXT("FillStringStructOut"));
		ASSERT_THAT(IsTrue(StringOutInvoker.IsValid(), TEXT("FillStringStructOut should be invokable")));
		if (!StringOutInvoker.IsValid())
		{
			return;
		}
		ASSERT_THAT(IsTrue(StringOutInvoker.AddParamSlot(ParamProperty, ParamSlot),
			TEXT("FillStringStructOut should expose TMap<FString,FStruct> out parameter slot")));
		MapProperty = CastField<FMapProperty>(ParamProperty);
		ASSERT_THAT(IsNotNull(MapProperty, TEXT("TMap<FString,FStruct> &out parameter should reflect as FMapProperty")));
		if (ParamSlot == nullptr || MapProperty == nullptr)
		{
			return;
		}
		ASSERT_THAT(IsTrue(StringOutInvoker.Call(), TEXT("FillStringStructOut should execute through reflection")));
		FScriptMapHelper StringOutHelper(MapProperty, ParamSlot);
		ASSERT_THAT(AreEqual(2, StringOutHelper.Num(), TEXT("TMap<FString,FStruct> &out should write two entries")));
		StructValueProperty = nullptr;
		StructValueAddress = nullptr;
		ASSERT_THAT(IsTrue(GetSimpleKeyStructMapValue<FStrProperty, FString>(
			*TestRunner, *MapProperty, ParamSlot, FString(TEXT("OutB")), StructValueProperty, StructValueAddress)));
		if (StructValueProperty == nullptr || StructValueAddress == nullptr)
		{
			return;
		}
		ASSERT_THAT(IsTrue(ExpectStructScoreLabelFields(*TestRunner, *ValueScoreProperty, *ValueLabelProperty, StructValueAddress,
			222, FString(TEXT("StringOutB")), TEXT("TMap<FString,FStruct> &out value"))));

		FFunctionInvoker StringInoutInvoker(*TestRunner, Actor, TEXT("MutateStringStructInout"));
		ASSERT_THAT(IsTrue(StringInoutInvoker.IsValid(), TEXT("MutateStringStructInout should be invokable")));
		if (!StringInoutInvoker.IsValid())
		{
			return;
		}
		ASSERT_THAT(IsTrue(StringInoutInvoker.AddParamSlot(ParamProperty, ParamSlot),
			TEXT("MutateStringStructInout should expose TMap<FString,FStruct> inout parameter slot")));
		MapProperty = CastField<FMapProperty>(ParamProperty);
		ASSERT_THAT(IsNotNull(MapProperty, TEXT("TMap<FString,FStruct> &inout parameter should reflect as FMapProperty")));
		if (ParamSlot == nullptr || MapProperty == nullptr)
		{
			return;
		}
		ASSERT_THAT(IsTrue(AddSimpleKeyStructValueToMap<FStrProperty, FString>(*TestRunner, *MapProperty, ParamSlot,
			FString(TEXT("InoutA")), *ValueScoreProperty, *ValueLabelProperty, 231, FString(TEXT("StringInoutA")))));
		ASSERT_THAT(IsTrue(StringInoutInvoker.Call(), TEXT("MutateStringStructInout should execute through reflection")));
		FScriptMapHelper StringInoutHelper(MapProperty, ParamSlot);
		ASSERT_THAT(AreEqual(2, StringInoutHelper.Num(), TEXT("TMap<FString,FStruct> &inout should add one entry")));
		StructValueProperty = nullptr;
		StructValueAddress = nullptr;
		ASSERT_THAT(IsTrue(GetSimpleKeyStructMapValue<FStrProperty, FString>(
			*TestRunner, *MapProperty, ParamSlot, FString(TEXT("InoutA")), StructValueProperty, StructValueAddress)));
		if (StructValueProperty == nullptr || StructValueAddress == nullptr)
		{
			return;
		}
		ASSERT_THAT(IsTrue(ExpectStructScoreLabelFields(*TestRunner, *ValueScoreProperty, *ValueLabelProperty, StructValueAddress,
			331, FString(TEXT("StringInoutMutated")), TEXT("TMap<FString,FStruct> &inout mutated value"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("StringStructInoutSawOriginal"), true,
			TEXT("TMap<FString,FStruct> &inout should read caller-provided entries"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("StringStructInoutMutated"), true,
			TEXT("TMap<FString,FStruct> &inout should update script-side state"))));
		ASSERT_THAT(IsTrue(GetMapNumByPath(*TestRunner, Actor, TEXT("StringStructInout"), Count),
			TEXT("TMap<FString,FStruct> &inout storage count should be readable")));
		ASSERT_THAT(AreEqual(2, Count, TEXT("TMap<FString,FStruct> &inout storage should contain two entries")));

		FFunctionInvoker StringReturnInvoker(*TestRunner, Actor, TEXT("ReturnStringStruct"));
		ASSERT_THAT(IsTrue(StringReturnInvoker.IsValid(), TEXT("ReturnStringStruct should be invokable")));
		if (!StringReturnInvoker.IsValid())
		{
			return;
		}
		ASSERT_THAT(IsTrue(StringReturnInvoker.Call(), TEXT("ReturnStringStruct should execute through reflection")));
		ReturnMapFunction = Actor->FindFunction(TEXT("ReturnStringStruct"));
		ASSERT_THAT(IsNotNull(ReturnMapFunction, TEXT("ReturnStringStruct should reflect as a UFunction")));
		if (ReturnMapFunction == nullptr)
		{
			return;
		}
		MapReturnProperty = CastField<FMapProperty>(ReturnMapFunction->GetReturnProperty());
		ASSERT_THAT(IsNotNull(MapReturnProperty, TEXT("TMap<FString,FStruct> return should reflect as FMapProperty")));
		if (MapReturnProperty == nullptr)
		{
			return;
		}
		ReturnSlot = MapReturnProperty->ContainerPtrToValuePtr<void>(StringReturnInvoker.GetParamsMemory());
		ASSERT_THAT(IsNotNull(ReturnSlot, TEXT("TMap<FString,FStruct> return slot should be readable")));
		if (ReturnSlot == nullptr)
		{
			return;
		}
		FScriptMapHelper StringReturnHelper(MapReturnProperty, ReturnSlot);
		ASSERT_THAT(AreEqual(2, StringReturnHelper.Num(), TEXT("TMap<FString,FStruct> return should contain two entries")));
		StructValueProperty = nullptr;
		StructValueAddress = nullptr;
		ASSERT_THAT(IsTrue(GetSimpleKeyStructMapValue<FStrProperty, FString>(
			*TestRunner, *MapReturnProperty, ReturnSlot, FString(TEXT("ReturnB")), StructValueProperty, StructValueAddress)));
		if (StructValueProperty == nullptr || StructValueAddress == nullptr)
		{
			return;
		}
		ASSERT_THAT(IsTrue(ExpectStructScoreLabelFields(*TestRunner, *ValueScoreProperty, *ValueLabelProperty, StructValueAddress,
			242, FString(TEXT("StringReturnB")), TEXT("TMap<FString,FStruct> return value"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("StringStructReturnPreserved"), true,
			TEXT("TMap<FString,FStruct> return should preserve script-side Find behavior"))));

		FFunctionInvoker StructStringValueInvoker(*TestRunner, Actor, TEXT("CountStructStringValue"));
		ASSERT_THAT(IsTrue(StructStringValueInvoker.IsValid(), TEXT("CountStructStringValue should be invokable")));
		if (!StructStringValueInvoker.IsValid())
		{
			return;
		}
		ASSERT_THAT(IsTrue(StructStringValueInvoker.AddParamSlot(ParamProperty, ParamSlot),
			TEXT("CountStructStringValue should expose TMap<FStruct,FString> parameter slot")));
		MapProperty = CastField<FMapProperty>(ParamProperty);
		ASSERT_THAT(IsNotNull(MapProperty, TEXT("TMap<FStruct,FString> value parameter should reflect as FMapProperty")));
		if (ParamSlot == nullptr || MapProperty == nullptr)
		{
			return;
		}
		ASSERT_THAT(IsTrue(AddStructKeyStringValueToMap(*TestRunner, *MapProperty, ParamSlot,
			*KeyIDProperty, *KeyTagProperty, 300, FName(TEXT("ValueA")), FString(TEXT("StructStringValueA")))));
		ASSERT_THAT(IsTrue(AddStructKeyStringValueToMap(*TestRunner, *MapProperty, ParamSlot,
			*KeyIDProperty, *KeyTagProperty, 301, FName(TEXT("ValueB")), FString(TEXT("StructStringValueB")))));
		ASSERT_THAT(AreEqual(2, StructStringValueInvoker.CallAndReturn<int32>(0),
			TEXT("TMap<FStruct,FString> by-value parameter should count caller-provided entries")));
		ASSERT_THAT(IsTrue(VerifyByPath<FIntProperty, int32>(*TestRunner, Actor, TEXT("StructStringValueCount"), 2,
			TEXT("TMap<FStruct,FString> by-value call should update script-side count"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("StructStringValuePreserved"), true,
			TEXT("TMap<FStruct,FString> by-value call should preserve struct key and string value"))));

		FFunctionInvoker StructStringInInvoker(*TestRunner, Actor, TEXT("CountStructStringIn"));
		ASSERT_THAT(IsTrue(StructStringInInvoker.IsValid(), TEXT("CountStructStringIn should be invokable")));
		if (!StructStringInInvoker.IsValid())
		{
			return;
		}
		ASSERT_THAT(IsTrue(StructStringInInvoker.AddParamSlot(ParamProperty, ParamSlot),
			TEXT("CountStructStringIn should expose TMap<FStruct,FString> const-ref parameter slot")));
		MapProperty = CastField<FMapProperty>(ParamProperty);
		ASSERT_THAT(IsNotNull(MapProperty, TEXT("TMap<FStruct,FString> &in parameter should reflect as FMapProperty")));
		if (ParamSlot == nullptr || MapProperty == nullptr)
		{
			return;
		}
		ASSERT_THAT(IsTrue(AddStructKeyStringValueToMap(*TestRunner, *MapProperty, ParamSlot,
			*KeyIDProperty, *KeyTagProperty, 310, FName(TEXT("InA")), FString(TEXT("StructStringInA")))));
		ASSERT_THAT(IsTrue(AddStructKeyStringValueToMap(*TestRunner, *MapProperty, ParamSlot,
			*KeyIDProperty, *KeyTagProperty, 311, FName(TEXT("InB")), FString(TEXT("StructStringInB")))));
		ASSERT_THAT(AreEqual(2, StructStringInInvoker.CallAndReturn<int32>(0),
			TEXT("TMap<FStruct,FString> const-ref parameter should count caller-provided entries")));
		ASSERT_THAT(IsTrue(VerifyByPath<FIntProperty, int32>(*TestRunner, Actor, TEXT("StructStringInCount"), 2,
			TEXT("TMap<FStruct,FString> const-ref call should update script-side count"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("StructStringInPreserved"), true,
			TEXT("TMap<FStruct,FString> const-ref call should preserve struct key and string value"))));

		FFunctionInvoker StructStringOutInvoker(*TestRunner, Actor, TEXT("FillStructStringOut"));
		ASSERT_THAT(IsTrue(StructStringOutInvoker.IsValid(), TEXT("FillStructStringOut should be invokable")));
		if (!StructStringOutInvoker.IsValid())
		{
			return;
		}
		ASSERT_THAT(IsTrue(StructStringOutInvoker.AddParamSlot(ParamProperty, ParamSlot),
			TEXT("FillStructStringOut should expose TMap<FStruct,FString> out parameter slot")));
		MapProperty = CastField<FMapProperty>(ParamProperty);
		ASSERT_THAT(IsNotNull(MapProperty, TEXT("TMap<FStruct,FString> &out parameter should reflect as FMapProperty")));
		if (ParamSlot == nullptr || MapProperty == nullptr)
		{
			return;
		}
		ASSERT_THAT(IsTrue(StructStringOutInvoker.Call(), TEXT("FillStructStringOut should execute through reflection")));
		FScriptMapHelper StructStringOutHelper(MapProperty, ParamSlot);
		ASSERT_THAT(AreEqual(2, StructStringOutHelper.Num(), TEXT("TMap<FStruct,FString> &out should write two entries")));
		ASSERT_THAT(IsTrue(GetSimpleMapValueByStructKey<FStrProperty, FString>(*TestRunner, *MapProperty, ParamSlot,
			*KeyIDProperty, *KeyTagProperty, 321, FName(TEXT("OutB")), StringValue)));
		ASSERT_THAT(AreEqual(FString(TEXT("StructStringOutB")), StringValue,
			TEXT("TMap<FStruct,FString> &out should preserve string values")));

		FFunctionInvoker StructStringInoutInvoker(*TestRunner, Actor, TEXT("MutateStructStringInout"));
		ASSERT_THAT(IsTrue(StructStringInoutInvoker.IsValid(), TEXT("MutateStructStringInout should be invokable")));
		if (!StructStringInoutInvoker.IsValid())
		{
			return;
		}
		ASSERT_THAT(IsTrue(StructStringInoutInvoker.AddParamSlot(ParamProperty, ParamSlot),
			TEXT("MutateStructStringInout should expose TMap<FStruct,FString> inout parameter slot")));
		MapProperty = CastField<FMapProperty>(ParamProperty);
		ASSERT_THAT(IsNotNull(MapProperty, TEXT("TMap<FStruct,FString> &inout parameter should reflect as FMapProperty")));
		if (ParamSlot == nullptr || MapProperty == nullptr)
		{
			return;
		}
		ASSERT_THAT(IsTrue(AddStructKeyStringValueToMap(*TestRunner, *MapProperty, ParamSlot,
			*KeyIDProperty, *KeyTagProperty, 330, FName(TEXT("InoutA")), FString(TEXT("StructStringInoutA")))));
		ASSERT_THAT(IsTrue(StructStringInoutInvoker.Call(), TEXT("MutateStructStringInout should execute through reflection")));
		FScriptMapHelper StructStringInoutHelper(MapProperty, ParamSlot);
		ASSERT_THAT(AreEqual(2, StructStringInoutHelper.Num(), TEXT("TMap<FStruct,FString> &inout should add one entry")));
		StringValue.Reset();
		ASSERT_THAT(IsTrue(GetSimpleMapValueByStructKey<FStrProperty, FString>(*TestRunner, *MapProperty, ParamSlot,
			*KeyIDProperty, *KeyTagProperty, 330, FName(TEXT("InoutA")), StringValue)));
		ASSERT_THAT(AreEqual(FString(TEXT("StructStringInoutMutated")), StringValue,
			TEXT("TMap<FStruct,FString> &inout should mutate existing value")));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("StructStringInoutSawOriginal"), true,
			TEXT("TMap<FStruct,FString> &inout should read caller-provided entries"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("StructStringInoutMutated"), true,
			TEXT("TMap<FStruct,FString> &inout should update script-side state"))));
		ASSERT_THAT(IsTrue(GetMapNumByPath(*TestRunner, Actor, TEXT("StructStringInout"), Count),
			TEXT("TMap<FStruct,FString> &inout storage count should be readable")));
		ASSERT_THAT(AreEqual(2, Count, TEXT("TMap<FStruct,FString> &inout storage should contain two entries")));

		FFunctionInvoker StructStringReturnInvoker(*TestRunner, Actor, TEXT("ReturnStructString"));
		ASSERT_THAT(IsTrue(StructStringReturnInvoker.IsValid(), TEXT("ReturnStructString should be invokable")));
		if (!StructStringReturnInvoker.IsValid())
		{
			return;
		}
		ASSERT_THAT(IsTrue(StructStringReturnInvoker.Call(), TEXT("ReturnStructString should execute through reflection")));
		ReturnMapFunction = Actor->FindFunction(TEXT("ReturnStructString"));
		ASSERT_THAT(IsNotNull(ReturnMapFunction, TEXT("ReturnStructString should reflect as a UFunction")));
		if (ReturnMapFunction == nullptr)
		{
			return;
		}
		MapReturnProperty = CastField<FMapProperty>(ReturnMapFunction->GetReturnProperty());
		ASSERT_THAT(IsNotNull(MapReturnProperty, TEXT("TMap<FStruct,FString> return should reflect as FMapProperty")));
		if (MapReturnProperty == nullptr)
		{
			return;
		}
		ReturnSlot = MapReturnProperty->ContainerPtrToValuePtr<void>(StructStringReturnInvoker.GetParamsMemory());
		ASSERT_THAT(IsNotNull(ReturnSlot, TEXT("TMap<FStruct,FString> return slot should be readable")));
		if (ReturnSlot == nullptr)
		{
			return;
		}
		FScriptMapHelper StructStringReturnHelper(MapReturnProperty, ReturnSlot);
		ASSERT_THAT(AreEqual(2, StructStringReturnHelper.Num(), TEXT("TMap<FStruct,FString> return should contain two entries")));
		StringValue.Reset();
		ASSERT_THAT(IsTrue(GetSimpleMapValueByStructKey<FStrProperty, FString>(*TestRunner, *MapReturnProperty, ReturnSlot,
			*KeyIDProperty, *KeyTagProperty, 341, FName(TEXT("ReturnB")), StringValue)));
		ASSERT_THAT(AreEqual(FString(TEXT("StructStringReturnB")), StringValue,
			TEXT("TMap<FStruct,FString> return should preserve string values")));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("StructStringReturnPreserved"), true,
			TEXT("TMap<FStruct,FString> return should preserve script-side Find behavior"))));

		FFunctionInvoker StructNameValueInvoker(*TestRunner, Actor, TEXT("CountStructNameValue"));
		ASSERT_THAT(IsTrue(StructNameValueInvoker.IsValid(), TEXT("CountStructNameValue should be invokable")));
		if (!StructNameValueInvoker.IsValid())
		{
			return;
		}
		ASSERT_THAT(IsTrue(StructNameValueInvoker.AddParamSlot(ParamProperty, ParamSlot),
			TEXT("CountStructNameValue should expose TMap<FStruct,FName> parameter slot")));
		MapProperty = CastField<FMapProperty>(ParamProperty);
		ASSERT_THAT(IsNotNull(MapProperty, TEXT("TMap<FStruct,FName> value parameter should reflect as FMapProperty")));
		if (ParamSlot == nullptr || MapProperty == nullptr)
		{
			return;
		}
		ASSERT_THAT(IsTrue(AddStructKeyNameValueToMap(*TestRunner, *MapProperty, ParamSlot,
			*KeyIDProperty, *KeyTagProperty, 400, FName(TEXT("ValueA")), FName(TEXT("StructNameValueA")))));
		ASSERT_THAT(IsTrue(AddStructKeyNameValueToMap(*TestRunner, *MapProperty, ParamSlot,
			*KeyIDProperty, *KeyTagProperty, 401, FName(TEXT("ValueB")), FName(TEXT("StructNameValueB")))));
		ASSERT_THAT(AreEqual(2, StructNameValueInvoker.CallAndReturn<int32>(0),
			TEXT("TMap<FStruct,FName> by-value parameter should count caller-provided entries")));
		ASSERT_THAT(IsTrue(VerifyByPath<FIntProperty, int32>(*TestRunner, Actor, TEXT("StructNameValueCount"), 2,
			TEXT("TMap<FStruct,FName> by-value call should update script-side count"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("StructNameValuePreserved"), true,
			TEXT("TMap<FStruct,FName> by-value call should preserve struct key and name value"))));

		FFunctionInvoker StructNameInInvoker(*TestRunner, Actor, TEXT("CountStructNameIn"));
		ASSERT_THAT(IsTrue(StructNameInInvoker.IsValid(), TEXT("CountStructNameIn should be invokable")));
		if (!StructNameInInvoker.IsValid())
		{
			return;
		}
		ASSERT_THAT(IsTrue(StructNameInInvoker.AddParamSlot(ParamProperty, ParamSlot),
			TEXT("CountStructNameIn should expose TMap<FStruct,FName> const-ref parameter slot")));
		MapProperty = CastField<FMapProperty>(ParamProperty);
		ASSERT_THAT(IsNotNull(MapProperty, TEXT("TMap<FStruct,FName> &in parameter should reflect as FMapProperty")));
		if (ParamSlot == nullptr || MapProperty == nullptr)
		{
			return;
		}
		ASSERT_THAT(IsTrue(AddStructKeyNameValueToMap(*TestRunner, *MapProperty, ParamSlot,
			*KeyIDProperty, *KeyTagProperty, 410, FName(TEXT("InA")), FName(TEXT("StructNameInA")))));
		ASSERT_THAT(IsTrue(AddStructKeyNameValueToMap(*TestRunner, *MapProperty, ParamSlot,
			*KeyIDProperty, *KeyTagProperty, 411, FName(TEXT("InB")), FName(TEXT("StructNameInB")))));
		ASSERT_THAT(AreEqual(2, StructNameInInvoker.CallAndReturn<int32>(0),
			TEXT("TMap<FStruct,FName> const-ref parameter should count caller-provided entries")));
		ASSERT_THAT(IsTrue(VerifyByPath<FIntProperty, int32>(*TestRunner, Actor, TEXT("StructNameInCount"), 2,
			TEXT("TMap<FStruct,FName> const-ref call should update script-side count"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("StructNameInPreserved"), true,
			TEXT("TMap<FStruct,FName> const-ref call should preserve struct key and name value"))));

		FFunctionInvoker StructNameOutInvoker(*TestRunner, Actor, TEXT("FillStructNameOut"));
		ASSERT_THAT(IsTrue(StructNameOutInvoker.IsValid(), TEXT("FillStructNameOut should be invokable")));
		if (!StructNameOutInvoker.IsValid())
		{
			return;
		}
		ASSERT_THAT(IsTrue(StructNameOutInvoker.AddParamSlot(ParamProperty, ParamSlot),
			TEXT("FillStructNameOut should expose TMap<FStruct,FName> out parameter slot")));
		MapProperty = CastField<FMapProperty>(ParamProperty);
		ASSERT_THAT(IsNotNull(MapProperty, TEXT("TMap<FStruct,FName> &out parameter should reflect as FMapProperty")));
		if (ParamSlot == nullptr || MapProperty == nullptr)
		{
			return;
		}
		ASSERT_THAT(IsTrue(StructNameOutInvoker.Call(), TEXT("FillStructNameOut should execute through reflection")));
		FScriptMapHelper StructNameOutHelper(MapProperty, ParamSlot);
		ASSERT_THAT(AreEqual(2, StructNameOutHelper.Num(), TEXT("TMap<FStruct,FName> &out should write two entries")));
		ASSERT_THAT(IsTrue(GetSimpleMapValueByStructKey<FNameProperty, FName>(*TestRunner, *MapProperty, ParamSlot,
			*KeyIDProperty, *KeyTagProperty, 421, FName(TEXT("OutB")), NameValue)));
		ASSERT_THAT(AreEqual(FName(TEXT("StructNameOutB")), NameValue,
			TEXT("TMap<FStruct,FName> &out should preserve name values")));

		FFunctionInvoker StructNameInoutInvoker(*TestRunner, Actor, TEXT("MutateStructNameInout"));
		ASSERT_THAT(IsTrue(StructNameInoutInvoker.IsValid(), TEXT("MutateStructNameInout should be invokable")));
		if (!StructNameInoutInvoker.IsValid())
		{
			return;
		}
		ASSERT_THAT(IsTrue(StructNameInoutInvoker.AddParamSlot(ParamProperty, ParamSlot),
			TEXT("MutateStructNameInout should expose TMap<FStruct,FName> inout parameter slot")));
		MapProperty = CastField<FMapProperty>(ParamProperty);
		ASSERT_THAT(IsNotNull(MapProperty, TEXT("TMap<FStruct,FName> &inout parameter should reflect as FMapProperty")));
		if (ParamSlot == nullptr || MapProperty == nullptr)
		{
			return;
		}
		ASSERT_THAT(IsTrue(AddStructKeyNameValueToMap(*TestRunner, *MapProperty, ParamSlot,
			*KeyIDProperty, *KeyTagProperty, 430, FName(TEXT("InoutA")), FName(TEXT("StructNameInoutA")))));
		ASSERT_THAT(IsTrue(StructNameInoutInvoker.Call(), TEXT("MutateStructNameInout should execute through reflection")));
		FScriptMapHelper StructNameInoutHelper(MapProperty, ParamSlot);
		ASSERT_THAT(AreEqual(2, StructNameInoutHelper.Num(), TEXT("TMap<FStruct,FName> &inout should add one entry")));
		NameValue = NAME_None;
		ASSERT_THAT(IsTrue(GetSimpleMapValueByStructKey<FNameProperty, FName>(*TestRunner, *MapProperty, ParamSlot,
			*KeyIDProperty, *KeyTagProperty, 430, FName(TEXT("InoutA")), NameValue)));
		ASSERT_THAT(AreEqual(FName(TEXT("StructNameInoutMutated")), NameValue,
			TEXT("TMap<FStruct,FName> &inout should mutate existing value")));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("StructNameInoutSawOriginal"), true,
			TEXT("TMap<FStruct,FName> &inout should read caller-provided entries"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("StructNameInoutMutated"), true,
			TEXT("TMap<FStruct,FName> &inout should update script-side state"))));
		ASSERT_THAT(IsTrue(GetMapNumByPath(*TestRunner, Actor, TEXT("StructNameInout"), Count),
			TEXT("TMap<FStruct,FName> &inout storage count should be readable")));
		ASSERT_THAT(AreEqual(2, Count, TEXT("TMap<FStruct,FName> &inout storage should contain two entries")));

		FFunctionInvoker StructNameReturnInvoker(*TestRunner, Actor, TEXT("ReturnStructName"));
		ASSERT_THAT(IsTrue(StructNameReturnInvoker.IsValid(), TEXT("ReturnStructName should be invokable")));
		if (!StructNameReturnInvoker.IsValid())
		{
			return;
		}
		ASSERT_THAT(IsTrue(StructNameReturnInvoker.Call(), TEXT("ReturnStructName should execute through reflection")));
		ReturnMapFunction = Actor->FindFunction(TEXT("ReturnStructName"));
		ASSERT_THAT(IsNotNull(ReturnMapFunction, TEXT("ReturnStructName should reflect as a UFunction")));
		if (ReturnMapFunction == nullptr)
		{
			return;
		}
		MapReturnProperty = CastField<FMapProperty>(ReturnMapFunction->GetReturnProperty());
		ASSERT_THAT(IsNotNull(MapReturnProperty, TEXT("TMap<FStruct,FName> return should reflect as FMapProperty")));
		if (MapReturnProperty == nullptr)
		{
			return;
		}
		ReturnSlot = MapReturnProperty->ContainerPtrToValuePtr<void>(StructNameReturnInvoker.GetParamsMemory());
		ASSERT_THAT(IsNotNull(ReturnSlot, TEXT("TMap<FStruct,FName> return slot should be readable")));
		if (ReturnSlot == nullptr)
		{
			return;
		}
		FScriptMapHelper StructNameReturnHelper(MapReturnProperty, ReturnSlot);
		ASSERT_THAT(AreEqual(2, StructNameReturnHelper.Num(), TEXT("TMap<FStruct,FName> return should contain two entries")));
		NameValue = NAME_None;
		ASSERT_THAT(IsTrue(GetSimpleMapValueByStructKey<FNameProperty, FName>(*TestRunner, *MapReturnProperty, ReturnSlot,
			*KeyIDProperty, *KeyTagProperty, 441, FName(TEXT("ReturnB")), NameValue)));
		ASSERT_THAT(AreEqual(FName(TEXT("StructNameReturnB")), NameValue,
			TEXT("TMap<FStruct,FName> return should preserve name values")));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("StructNameReturnPreserved"), true,
			TEXT("TMap<FStruct,FName> return should preserve script-side Find behavior"))));

		UObject* ObjectValueA = MakeObjectValue(501);
		UObject* ObjectValueB = MakeObjectValue(502);
		UObject* ObjectInA = MakeObjectValue(511);
		UObject* ObjectInB = MakeObjectValue(512);
		UObject* ObjectInoutA = MakeObjectValue(531);
		ASSERT_THAT(IsNotNull(ObjectValueA, TEXT("Object map value A should be created")));
		ASSERT_THAT(IsNotNull(ObjectValueB, TEXT("Object map value B should be created")));
		ASSERT_THAT(IsNotNull(ObjectInA, TEXT("Object map in A should be created")));
		ASSERT_THAT(IsNotNull(ObjectInB, TEXT("Object map in B should be created")));
		ASSERT_THAT(IsNotNull(ObjectInoutA, TEXT("Object map inout A should be created")));
		if (ObjectValueA == nullptr || ObjectValueB == nullptr || ObjectInA == nullptr || ObjectInB == nullptr || ObjectInoutA == nullptr)
		{
			return;
		}

		FFunctionInvoker StructObjectValueInvoker(*TestRunner, Actor, TEXT("CountStructObjectValue"));
		ASSERT_THAT(IsTrue(StructObjectValueInvoker.IsValid(), TEXT("CountStructObjectValue should be invokable")));
		if (!StructObjectValueInvoker.IsValid())
		{
			return;
		}
		ASSERT_THAT(IsTrue(StructObjectValueInvoker.AddParamSlot(ParamProperty, ParamSlot),
			TEXT("CountStructObjectValue should expose TMap<FStruct,UObject> parameter slot")));
		MapProperty = CastField<FMapProperty>(ParamProperty);
		ASSERT_THAT(IsNotNull(MapProperty, TEXT("TMap<FStruct,UObject> value parameter should reflect as FMapProperty")));
		if (ParamSlot == nullptr || MapProperty == nullptr)
		{
			return;
		}
		ASSERT_THAT(IsTrue(AddStructKeyObjectValueToMap(*TestRunner, *MapProperty, ParamSlot,
			*KeyIDProperty, *KeyTagProperty, 500, FName(TEXT("ValueA")), ObjectValueA)));
		ASSERT_THAT(IsTrue(AddStructKeyObjectValueToMap(*TestRunner, *MapProperty, ParamSlot,
			*KeyIDProperty, *KeyTagProperty, 501, FName(TEXT("ValueB")), ObjectValueB)));
		ASSERT_THAT(AreEqual(2, StructObjectValueInvoker.CallAndReturn<int32>(0),
			TEXT("TMap<FStruct,UObject> by-value parameter should count caller-provided entries")));
		ASSERT_THAT(IsTrue(VerifyByPath<FIntProperty, int32>(*TestRunner, Actor, TEXT("StructObjectValueCount"), 2,
			TEXT("TMap<FStruct,UObject> by-value call should update script-side count"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("StructObjectValuePreserved"), true,
			TEXT("TMap<FStruct,UObject> by-value call should preserve struct key and object value"))));

		FFunctionInvoker StructObjectInInvoker(*TestRunner, Actor, TEXT("CountStructObjectIn"));
		ASSERT_THAT(IsTrue(StructObjectInInvoker.IsValid(), TEXT("CountStructObjectIn should be invokable")));
		if (!StructObjectInInvoker.IsValid())
		{
			return;
		}
		ASSERT_THAT(IsTrue(StructObjectInInvoker.AddParamSlot(ParamProperty, ParamSlot),
			TEXT("CountStructObjectIn should expose TMap<FStruct,UObject> const-ref parameter slot")));
		MapProperty = CastField<FMapProperty>(ParamProperty);
		ASSERT_THAT(IsNotNull(MapProperty, TEXT("TMap<FStruct,UObject> &in parameter should reflect as FMapProperty")));
		if (ParamSlot == nullptr || MapProperty == nullptr)
		{
			return;
		}
		ASSERT_THAT(IsTrue(AddStructKeyObjectValueToMap(*TestRunner, *MapProperty, ParamSlot,
			*KeyIDProperty, *KeyTagProperty, 510, FName(TEXT("InA")), ObjectInA)));
		ASSERT_THAT(IsTrue(AddStructKeyObjectValueToMap(*TestRunner, *MapProperty, ParamSlot,
			*KeyIDProperty, *KeyTagProperty, 511, FName(TEXT("InB")), ObjectInB)));
		ASSERT_THAT(AreEqual(2, StructObjectInInvoker.CallAndReturn<int32>(0),
			TEXT("TMap<FStruct,UObject> const-ref parameter should count caller-provided entries")));
		ASSERT_THAT(IsTrue(VerifyByPath<FIntProperty, int32>(*TestRunner, Actor, TEXT("StructObjectInCount"), 2,
			TEXT("TMap<FStruct,UObject> const-ref call should update script-side count"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("StructObjectInPreserved"), true,
			TEXT("TMap<FStruct,UObject> const-ref call should preserve struct key and object value"))));

		FFunctionInvoker StructObjectOutInvoker(*TestRunner, Actor, TEXT("FillStructObjectOut"));
		ASSERT_THAT(IsTrue(StructObjectOutInvoker.IsValid(), TEXT("FillStructObjectOut should be invokable")));
		if (!StructObjectOutInvoker.IsValid())
		{
			return;
		}
		ASSERT_THAT(IsTrue(StructObjectOutInvoker.AddParamSlot(ParamProperty, ParamSlot),
			TEXT("FillStructObjectOut should expose TMap<FStruct,UObject> out parameter slot")));
		MapProperty = CastField<FMapProperty>(ParamProperty);
		ASSERT_THAT(IsNotNull(MapProperty, TEXT("TMap<FStruct,UObject> &out parameter should reflect as FMapProperty")));
		if (ParamSlot == nullptr || MapProperty == nullptr)
		{
			return;
		}
		ASSERT_THAT(IsTrue(StructObjectOutInvoker.Call(), TEXT("FillStructObjectOut should execute through reflection")));
		FScriptMapHelper StructObjectOutHelper(MapProperty, ParamSlot);
		ASSERT_THAT(AreEqual(2, StructObjectOutHelper.Num(), TEXT("TMap<FStruct,UObject> &out should write two entries")));
		ObjectValue = nullptr;
		ASSERT_THAT(IsTrue(GetObjectMapValueByStructKey(*TestRunner, *MapProperty, ParamSlot,
			*KeyIDProperty, *KeyTagProperty, 521, FName(TEXT("OutB")), ObjectValue)));
		ASSERT_THAT(IsNotNull(ObjectValue, TEXT("TMap<FStruct,UObject> &out should preserve object references")));
		if (ObjectValue == nullptr)
		{
			return;
		}
		ASSERT_THAT(AreEqual(522, ObjectValueProperty->GetPropertyValue_InContainer(ObjectValue),
			TEXT("TMap<FStruct,UObject> &out should preserve object fields")));

		FFunctionInvoker StructObjectInoutInvoker(*TestRunner, Actor, TEXT("MutateStructObjectInout"));
		ASSERT_THAT(IsTrue(StructObjectInoutInvoker.IsValid(), TEXT("MutateStructObjectInout should be invokable")));
		if (!StructObjectInoutInvoker.IsValid())
		{
			return;
		}
		ASSERT_THAT(IsTrue(StructObjectInoutInvoker.AddParamSlot(ParamProperty, ParamSlot),
			TEXT("MutateStructObjectInout should expose TMap<FStruct,UObject> inout parameter slot")));
		MapProperty = CastField<FMapProperty>(ParamProperty);
		ASSERT_THAT(IsNotNull(MapProperty, TEXT("TMap<FStruct,UObject> &inout parameter should reflect as FMapProperty")));
		if (ParamSlot == nullptr || MapProperty == nullptr)
		{
			return;
		}
		ASSERT_THAT(IsTrue(AddStructKeyObjectValueToMap(*TestRunner, *MapProperty, ParamSlot,
			*KeyIDProperty, *KeyTagProperty, 530, FName(TEXT("InoutA")), ObjectInoutA)));
		ASSERT_THAT(IsTrue(StructObjectInoutInvoker.Call(), TEXT("MutateStructObjectInout should execute through reflection")));
		FScriptMapHelper StructObjectInoutHelper(MapProperty, ParamSlot);
		ASSERT_THAT(AreEqual(2, StructObjectInoutHelper.Num(), TEXT("TMap<FStruct,UObject> &inout should add one entry")));
		ObjectValue = nullptr;
		ASSERT_THAT(IsTrue(GetObjectMapValueByStructKey(*TestRunner, *MapProperty, ParamSlot,
			*KeyIDProperty, *KeyTagProperty, 530, FName(TEXT("InoutA")), ObjectValue)));
		ASSERT_THAT(IsNotNull(ObjectValue, TEXT("TMap<FStruct,UObject> &inout should preserve object references")));
		if (ObjectValue == nullptr)
		{
			return;
		}
		ASSERT_THAT(AreEqual(631, ObjectValueProperty->GetPropertyValue_InContainer(ObjectValue),
			TEXT("TMap<FStruct,UObject> &inout should mutate existing object value")));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("StructObjectInoutSawOriginal"), true,
			TEXT("TMap<FStruct,UObject> &inout should read caller-provided entries"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("StructObjectInoutMutated"), true,
			TEXT("TMap<FStruct,UObject> &inout should update script-side state"))));
		ASSERT_THAT(IsTrue(GetMapNumByPath(*TestRunner, Actor, TEXT("StructObjectInout"), Count),
			TEXT("TMap<FStruct,UObject> &inout storage count should be readable")));
		ASSERT_THAT(AreEqual(2, Count, TEXT("TMap<FStruct,UObject> &inout storage should contain two entries")));

		FFunctionInvoker StructObjectReturnInvoker(*TestRunner, Actor, TEXT("ReturnStructObject"));
		ASSERT_THAT(IsTrue(StructObjectReturnInvoker.IsValid(), TEXT("ReturnStructObject should be invokable")));
		if (!StructObjectReturnInvoker.IsValid())
		{
			return;
		}
		ASSERT_THAT(IsTrue(StructObjectReturnInvoker.Call(), TEXT("ReturnStructObject should execute through reflection")));
		ReturnMapFunction = Actor->FindFunction(TEXT("ReturnStructObject"));
		ASSERT_THAT(IsNotNull(ReturnMapFunction, TEXT("ReturnStructObject should reflect as a UFunction")));
		if (ReturnMapFunction == nullptr)
		{
			return;
		}
		MapReturnProperty = CastField<FMapProperty>(ReturnMapFunction->GetReturnProperty());
		ASSERT_THAT(IsNotNull(MapReturnProperty, TEXT("TMap<FStruct,UObject> return should reflect as FMapProperty")));
		if (MapReturnProperty == nullptr)
		{
			return;
		}
		ReturnSlot = MapReturnProperty->ContainerPtrToValuePtr<void>(StructObjectReturnInvoker.GetParamsMemory());
		ASSERT_THAT(IsNotNull(ReturnSlot, TEXT("TMap<FStruct,UObject> return slot should be readable")));
		if (ReturnSlot == nullptr)
		{
			return;
		}
		FScriptMapHelper StructObjectReturnHelper(MapReturnProperty, ReturnSlot);
		ASSERT_THAT(AreEqual(2, StructObjectReturnHelper.Num(), TEXT("TMap<FStruct,UObject> return should contain two entries")));
		ObjectValue = nullptr;
		ASSERT_THAT(IsTrue(GetObjectMapValueByStructKey(*TestRunner, *MapReturnProperty, ReturnSlot,
			*KeyIDProperty, *KeyTagProperty, 541, FName(TEXT("ReturnB")), ObjectValue)));
		ASSERT_THAT(IsNotNull(ObjectValue, TEXT("TMap<FStruct,UObject> return should preserve object references")));
		if (ObjectValue == nullptr)
		{
			return;
		}
		ASSERT_THAT(AreEqual(542, ObjectValueProperty->GetPropertyValue_InContainer(ObjectValue),
			TEXT("TMap<FStruct,UObject> return should preserve object fields")));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("StructObjectReturnPreserved"), true,
			TEXT("TMap<FStruct,UObject> return should preserve script-side Find behavior"))));
	}
};

TEST_CASE("AngelscriptBind.Game.UStructMapParametersCoverage.UStructMapKeyValueParameterAndReturnMatrix", "[Game][UStructMapParametersCoverage]")
{
	FBindFixture_RuntimeUStructMapParametersCoverageTests_UStructMapParametersCoverage_0 FixtureInstance;
	FixtureInstance.UStructMapKeyValueParameterAndReturnMatrix();
}


#endif
