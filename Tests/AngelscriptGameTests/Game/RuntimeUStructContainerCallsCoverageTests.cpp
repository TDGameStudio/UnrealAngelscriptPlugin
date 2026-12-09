#include "BindTestHarness.h"
#include "Game/HeadlessGameWorld.h"
#include "Bindings/RuntimePreprocessorTestUtils.h"
#include "Bindings/RuntimeBoundValueTestInvokers.h"
#include "UObject/StructOnScope.h"
#include "Bindings/RuntimeStructMemberTestAccess.h"
#include "Bindings/RuntimeTestPropertyPaths.h"
#include "GameFramework/Actor.h"

#if WITH_ANGELSCRIPT_TESTS

using namespace AngelscriptPreprocessorTestUtils;
using namespace AngelscriptStructMemberAccess;
using namespace AngelscriptTestPropertyPaths;

struct FBindFixture_RuntimeUStructContainerCallsCoverageTests_UStructContainerCallsCoverage_0 : ::AngelscriptBindTest::FBindTestFixtureBase
{
	using UStructContainerCallsCoverage = FBindFixture_RuntimeUStructContainerCallsCoverageTests_UStructContainerCallsCoverage_0;

	static UClass* CompileStructContainerCallsActorClass(FRuntimeLiteralFixture& Runtime, const TCHAR* File, const FString& Source, const TCHAR* Name)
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

	void UStructReflectedContainerParameterInvocation()
	{
		FRuntimeLiteralFixture Runtime(*TestRunner);
		const FString Source = TEXT(R"AS(
			USTRUCT(BlueprintType)
			struct FReflectedContainerItem
			{
				UPROPERTY()
				int ID = 0;

				UPROPERTY()
				FName Tag;

				bool opEquals(const FReflectedContainerItem& Other) const
				{
					return ID == Other.ID && Tag == Other.Tag;
				}

				uint32 Hash() const
				{
					return uint32(ID * 257) + Tag.GetHash();
				}
			}

			UCLASS()
			class ACoverageStructReflectedContainerActor : AActor
			{
				UPROPERTY()
				int LastArrayValueCount = 0;

				UPROPERTY()
				int LastArrayInCount = 0;

				UPROPERTY()
				int LastMapValueCount = 0;

				UPROPERTY()
				int LastMapInCount = 0;

				UPROPERTY()
				int LastSetValueCount = 0;

				UPROPERTY()
				int LastSetInCount = 0;

				UPROPERTY()
				bool bArrayValuePreserved = false;

				UPROPERTY()
				bool bMapValuePreserved = false;

				UPROPERTY()
				bool bSetValuePreserved = false;

				FReflectedContainerItem MakeItem(int ID, FName Tag)
				{
					FReflectedContainerItem Item;
					Item.ID = ID;
					Item.Tag = Tag;
					return Item;
				}

				UFUNCTION(BlueprintCallable)
				int CountArrayValue(TArray<FReflectedContainerItem> Items)
				{
					LastArrayValueCount = Items.Num();
					bArrayValuePreserved = Items.Num() == 2 && Items[1].ID == 11 && Items[1].Tag == FName("ArrayValueB");
					return LastArrayValueCount;
				}

				UFUNCTION(BlueprintCallable)
				int CountArrayIn(const TArray<FReflectedContainerItem>& Items)
				{
					LastArrayInCount = Items.Num();
					return LastArrayInCount;
				}

				UFUNCTION(BlueprintCallable)
				void FillArrayOut(TArray<FReflectedContainerItem>& Items)
				{
					Items.Add(MakeItem(20, FName("ArrayOutA")));
					Items.Add(MakeItem(21, FName("ArrayOutB")));
				}

				UFUNCTION(BlueprintCallable)
				void MutateArrayInout(TArray<FReflectedContainerItem>& Items)
				{
					FReflectedContainerItem First = Items[0];
					First.ID += 100;
					First.Tag = FName("ArrayInoutMutated");
					Items[0] = First;
					Items.Add(MakeItem(22, FName("ArrayInoutAdded")));
				}

				UFUNCTION(BlueprintCallable)
				TArray<FReflectedContainerItem> ReturnArray()
				{
					TArray<FReflectedContainerItem> Items;
					Items.Add(MakeItem(23, FName("ArrayReturnA")));
					Items.Add(MakeItem(24, FName("ArrayReturnB")));
					return Items;
				}

				UFUNCTION(BlueprintCallable)
				int CountMapValue(TMap<int, FReflectedContainerItem> Items)
				{
					LastMapValueCount = Items.Num();
					FReflectedContainerItem Found;
					bMapValuePreserved = Items.Find(12, Found) && Found.ID == 12 && Found.Tag == FName("MapValueB");
					return LastMapValueCount;
				}

				UFUNCTION(BlueprintCallable)
				int CountMapIn(const TMap<int, FReflectedContainerItem>& Items)
				{
					LastMapInCount = Items.Num();
					return LastMapInCount;
				}

				UFUNCTION(BlueprintCallable)
				void FillMapOut(TMap<int, FReflectedContainerItem>& Items)
				{
					Items.Add(30, MakeItem(30, FName("MapOutA")));
					Items.Add(31, MakeItem(31, FName("MapOutB")));
				}

				UFUNCTION(BlueprintCallable)
				void MutateMapInout(TMap<int, FReflectedContainerItem>& Items)
				{
					Items[10] = MakeItem(110, FName("MapInoutMutated"));
					Items.Add(32, MakeItem(32, FName("MapInoutAdded")));
				}

				UFUNCTION(BlueprintCallable)
				TMap<int, FReflectedContainerItem> ReturnMap()
				{
					TMap<int, FReflectedContainerItem> Items;
					Items.Add(33, MakeItem(33, FName("MapReturnA")));
					Items.Add(34, MakeItem(34, FName("MapReturnB")));
					return Items;
				}

				UFUNCTION(BlueprintCallable)
				int CountSetValue(TSet<FReflectedContainerItem> Items)
				{
					LastSetValueCount = Items.Num();
					bSetValuePreserved = Items.Contains(MakeItem(11, FName("SetValueB")));
					return LastSetValueCount;
				}

				UFUNCTION(BlueprintCallable)
				int CountSetIn(const TSet<FReflectedContainerItem>& Items)
				{
					LastSetInCount = Items.Num();
					return LastSetInCount;
				}

				UFUNCTION(BlueprintCallable)
				void FillSetOut(TSet<FReflectedContainerItem>& Items)
				{
					Items.Add(MakeItem(40, FName("SetOutA")));
					Items.Add(MakeItem(41, FName("SetOutB")));
				}

				UFUNCTION(BlueprintCallable)
				void MutateSetInout(TSet<FReflectedContainerItem>& Items)
				{
					Items.Remove(MakeItem(10, FName("SetValueA")));
					Items.Add(MakeItem(42, FName("SetInoutAdded")));
				}

				UFUNCTION(BlueprintCallable)
				TSet<FReflectedContainerItem> ReturnSet()
				{
					TSet<FReflectedContainerItem> Items;
					Items.Add(MakeItem(43, FName("SetReturnA")));
					Items.Add(MakeItem(44, FName("SetReturnB")));
					return Items;
				}
			}
			)AS");
		UClass* ScriptClass = CompileStructContainerCallsActorClass(Runtime, TEXT("ASCoverageUStructReflectedContainerParameterInvocation.as"), Source, TEXT("ACoverageStructReflectedContainerActor"));
		ASSERT_THAT(IsNotNull(ScriptClass, TEXT("UStruct reflected container parameter actor should compile")));
		if (ScriptClass == nullptr)
		{
			return;
		}

		FActorTestSpawner Spawner;
		Spawner.InitializeGameSubsystems();
		ASSERT_THAT(IsTrue(ScriptClass->IsChildOf(AActor::StaticClass())));
		AActor* Actor = &Spawner.SpawnActorAt<AActor>(FVector::ZeroVector, FRotator::ZeroRotator, FActorSpawnParameters(), ScriptClass);
		ASSERT_THAT(IsNotNull(Actor, TEXT("UStruct reflected container parameter actor should spawn")));
		if (Actor == nullptr)
		{
			return;
		}

		FFunctionInvoker ArrayValueInvoker(*TestRunner, Actor, TEXT("CountArrayValue"));
		ASSERT_THAT(IsTrue(ArrayValueInvoker.IsValid(), TEXT("CountArrayValue should be invokable")));
		if (!ArrayValueInvoker.IsValid())
		{
			return;
		}

		FProperty* ParamProperty = nullptr;
		void* ParamSlot = nullptr;
		ASSERT_THAT(IsTrue(ArrayValueInvoker.AddParamSlot(ParamProperty, ParamSlot),
			TEXT("CountArrayValue should expose TArray<FStruct> parameter slot")));
		FArrayProperty* ArrayProperty = CastField<FArrayProperty>(ParamProperty);
		ASSERT_THAT(IsNotNull(ArrayProperty, TEXT("TArray<FStruct> value parameter should reflect as FArrayProperty")));
		FStructProperty* ItemStructProperty = ArrayProperty != nullptr ? CastField<FStructProperty>(ArrayProperty->Inner) : nullptr;
		ASSERT_THAT(IsNotNull(ItemStructProperty, TEXT("TArray<FStruct> inner should reflect as FStructProperty")));
		if (ParamSlot == nullptr || ArrayProperty == nullptr || ItemStructProperty == nullptr || ItemStructProperty->Struct == nullptr)
		{
			return;
		}

		FIntProperty* IDProperty = FindFProperty<FIntProperty>(ItemStructProperty->Struct, TEXT("ID"));
		FNameProperty* TagProperty = FindFProperty<FNameProperty>(ItemStructProperty->Struct, TEXT("Tag"));
		ASSERT_THAT(IsNotNull(IDProperty, TEXT("Reflected container item should expose ID")));
		ASSERT_THAT(IsNotNull(TagProperty, TEXT("Reflected container item should expose Tag")));
		if (IDProperty == nullptr || TagProperty == nullptr)
		{
			return;
		}

		ASSERT_THAT(IsTrue(AddStructItemToArray(*TestRunner, *ArrayProperty, ParamSlot, *IDProperty, *TagProperty, 10, FName(TEXT("ArrayValueA")))));
		ASSERT_THAT(IsTrue(AddStructItemToArray(*TestRunner, *ArrayProperty, ParamSlot, *IDProperty, *TagProperty, 11, FName(TEXT("ArrayValueB")))));
		ASSERT_THAT(AreEqual(2, ArrayValueInvoker.CallAndReturn<int32>(0),
			TEXT("Reflected TArray<FStruct> by-value parameter should count caller-provided items")));
		ASSERT_THAT(IsTrue(VerifyByPath<FIntProperty, int32>(*TestRunner, Actor, TEXT("LastArrayValueCount"), 2,
			TEXT("Reflected TArray<FStruct> by-value call should update script-side state"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("bArrayValuePreserved"), true,
			TEXT("Reflected TArray<FStruct> by-value call should preserve struct fields"))));

		FFunctionInvoker ArrayInInvoker(*TestRunner, Actor, TEXT("CountArrayIn"));
		ASSERT_THAT(IsTrue(ArrayInInvoker.IsValid(), TEXT("CountArrayIn should be invokable")));
		if (!ArrayInInvoker.IsValid())
		{
			return;
		}

		ASSERT_THAT(IsTrue(ArrayInInvoker.AddParamSlot(ParamProperty, ParamSlot),
			TEXT("CountArrayIn should expose TArray<FStruct> const ref parameter slot")));
		ArrayProperty = CastField<FArrayProperty>(ParamProperty);
		ASSERT_THAT(IsNotNull(ArrayProperty, TEXT("TArray<FStruct> &in parameter should reflect as FArrayProperty")));
		if (ParamSlot == nullptr || ArrayProperty == nullptr)
		{
			return;
		}
		ASSERT_THAT(IsTrue(AddStructItemToArray(*TestRunner, *ArrayProperty, ParamSlot, *IDProperty, *TagProperty, 12, FName(TEXT("ArrayInA")))));
		ASSERT_THAT(IsTrue(AddStructItemToArray(*TestRunner, *ArrayProperty, ParamSlot, *IDProperty, *TagProperty, 13, FName(TEXT("ArrayInB")))));
		ASSERT_THAT(AreEqual(2, ArrayInInvoker.CallAndReturn<int32>(0),
			TEXT("Reflected TArray<FStruct> &in parameter should count caller-provided items")));
		ASSERT_THAT(IsTrue(VerifyByPath<FIntProperty, int32>(*TestRunner, Actor, TEXT("LastArrayInCount"), 2,
			TEXT("Reflected TArray<FStruct> &in call should update script-side state"))));

		FFunctionInvoker ArrayOutInvoker(*TestRunner, Actor, TEXT("FillArrayOut"));
		ASSERT_THAT(IsTrue(ArrayOutInvoker.IsValid(), TEXT("FillArrayOut should be invokable")));
		if (!ArrayOutInvoker.IsValid())
		{
			return;
		}
		ASSERT_THAT(IsTrue(ArrayOutInvoker.AddParamSlot(ParamProperty, ParamSlot),
			TEXT("FillArrayOut should expose TArray<FStruct> out parameter slot")));
		ArrayProperty = CastField<FArrayProperty>(ParamProperty);
		ASSERT_THAT(IsNotNull(ArrayProperty, TEXT("TArray<FStruct> &out parameter should reflect as FArrayProperty")));
		if (ParamSlot == nullptr || ArrayProperty == nullptr)
		{
			return;
		}
		ASSERT_THAT(IsTrue(ArrayOutInvoker.Call(), TEXT("FillArrayOut should execute through reflection")));
		FScriptArrayHelper ArrayOutHelper(ArrayProperty, ParamSlot);
		ASSERT_THAT(AreEqual(2, ArrayOutHelper.Num(), TEXT("Reflected TArray<FStruct> &out parameter should write two items")));
		const void* ArrayItemAddress = nullptr;
		ASSERT_THAT(IsTrue(GetArrayStructItem(*TestRunner, *ArrayProperty, ParamSlot, 1, ArrayItemAddress)));
		if (ArrayItemAddress == nullptr)
		{
			return;
		}
		ASSERT_THAT(IsTrue(ExpectStructItemFields(*TestRunner, *IDProperty, *TagProperty, ArrayItemAddress, 21, FName(TEXT("ArrayOutB")),
			TEXT("Reflected TArray<FStruct> &out second item"))));

		FFunctionInvoker ArrayInoutInvoker(*TestRunner, Actor, TEXT("MutateArrayInout"));
		ASSERT_THAT(IsTrue(ArrayInoutInvoker.IsValid(), TEXT("MutateArrayInout should be invokable")));
		if (!ArrayInoutInvoker.IsValid())
		{
			return;
		}
		ASSERT_THAT(IsTrue(ArrayInoutInvoker.AddParamSlot(ParamProperty, ParamSlot),
			TEXT("MutateArrayInout should expose TArray<FStruct> inout parameter slot")));
		ArrayProperty = CastField<FArrayProperty>(ParamProperty);
		ASSERT_THAT(IsNotNull(ArrayProperty, TEXT("TArray<FStruct> &inout parameter should reflect as FArrayProperty")));
		if (ParamSlot == nullptr || ArrayProperty == nullptr)
		{
			return;
		}
		ASSERT_THAT(IsTrue(AddStructItemToArray(*TestRunner, *ArrayProperty, ParamSlot, *IDProperty, *TagProperty, 14, FName(TEXT("ArrayInoutA")))));
		ASSERT_THAT(IsTrue(ArrayInoutInvoker.Call(), TEXT("MutateArrayInout should execute through reflection")));
		FScriptArrayHelper ArrayInoutHelper(ArrayProperty, ParamSlot);
		ASSERT_THAT(AreEqual(2, ArrayInoutHelper.Num(), TEXT("Reflected TArray<FStruct> &inout parameter should append one item")));
		ArrayItemAddress = nullptr;
		ASSERT_THAT(IsTrue(GetArrayStructItem(*TestRunner, *ArrayProperty, ParamSlot, 0, ArrayItemAddress)));
		if (ArrayItemAddress == nullptr)
		{
			return;
		}
		ASSERT_THAT(IsTrue(ExpectStructItemFields(*TestRunner, *IDProperty, *TagProperty, ArrayItemAddress, 114, FName(TEXT("ArrayInoutMutated")),
			TEXT("Reflected TArray<FStruct> &inout first item"))));

		FFunctionInvoker ArrayReturnInvoker(*TestRunner, Actor, TEXT("ReturnArray"));
		ASSERT_THAT(IsTrue(ArrayReturnInvoker.IsValid(), TEXT("ReturnArray should be invokable")));
		if (!ArrayReturnInvoker.IsValid())
		{
			return;
		}
		ASSERT_THAT(IsTrue(ArrayReturnInvoker.Call(), TEXT("ReturnArray should execute through reflection")));
		UFunction* ReturnArrayFunction = Actor->FindFunction(TEXT("ReturnArray"));
		ASSERT_THAT(IsNotNull(ReturnArrayFunction, TEXT("ReturnArray should reflect as a UFunction")));
		if (ReturnArrayFunction == nullptr)
		{
			return;
		}
		FArrayProperty* ArrayReturnProperty = CastField<FArrayProperty>(ReturnArrayFunction->GetReturnProperty());
		ASSERT_THAT(IsNotNull(ArrayReturnProperty, TEXT("TArray<FStruct> return should reflect as FArrayProperty")));
		if (ArrayReturnProperty == nullptr)
		{
			return;
		}
		void* ReturnSlot = ArrayReturnProperty->ContainerPtrToValuePtr<void>(ArrayReturnInvoker.GetParamsMemory());
		ASSERT_THAT(IsNotNull(ReturnSlot, TEXT("TArray<FStruct> return slot should be readable")));
		if (ReturnSlot == nullptr)
		{
			return;
		}
		FScriptArrayHelper ArrayReturnHelper(ArrayReturnProperty, ReturnSlot);
		ASSERT_THAT(AreEqual(2, ArrayReturnHelper.Num(), TEXT("Reflected TArray<FStruct> return should contain two items")));
		ArrayItemAddress = nullptr;
		ASSERT_THAT(IsTrue(GetArrayStructItem(*TestRunner, *ArrayReturnProperty, ReturnSlot, 1, ArrayItemAddress)));
		if (ArrayItemAddress == nullptr)
		{
			return;
		}
		ASSERT_THAT(IsTrue(ExpectStructItemFields(*TestRunner, *IDProperty, *TagProperty, ArrayItemAddress, 24, FName(TEXT("ArrayReturnB")),
			TEXT("Reflected TArray<FStruct> return second item"))));

		FFunctionInvoker MapValueInvoker(*TestRunner, Actor, TEXT("CountMapValue"));
		ASSERT_THAT(IsTrue(MapValueInvoker.IsValid(), TEXT("CountMapValue should be invokable")));
		if (!MapValueInvoker.IsValid())
		{
			return;
		}
		ASSERT_THAT(IsTrue(MapValueInvoker.AddParamSlot(ParamProperty, ParamSlot),
			TEXT("CountMapValue should expose TMap<int,FStruct> parameter slot")));
		FMapProperty* MapProperty = CastField<FMapProperty>(ParamProperty);
		ASSERT_THAT(IsNotNull(MapProperty, TEXT("TMap<int,FStruct> value parameter should reflect as FMapProperty")));
		if (ParamSlot == nullptr || MapProperty == nullptr)
		{
			return;
		}
		ASSERT_THAT(IsTrue(AddStructItemToMap(*TestRunner, *MapProperty, ParamSlot, *IDProperty, *TagProperty, 10, 10, FName(TEXT("MapValueA")))));
		ASSERT_THAT(IsTrue(AddStructItemToMap(*TestRunner, *MapProperty, ParamSlot, *IDProperty, *TagProperty, 12, 12, FName(TEXT("MapValueB")))));
		ASSERT_THAT(AreEqual(2, MapValueInvoker.CallAndReturn<int32>(0),
			TEXT("Reflected TMap<int,FStruct> by-value parameter should count caller-provided entries")));
		ASSERT_THAT(IsTrue(VerifyByPath<FIntProperty, int32>(*TestRunner, Actor, TEXT("LastMapValueCount"), 2,
			TEXT("Reflected TMap<int,FStruct> by-value call should update script-side state"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("bMapValuePreserved"), true,
			TEXT("Reflected TMap<int,FStruct> by-value call should preserve struct fields"))));

		FFunctionInvoker MapInInvoker(*TestRunner, Actor, TEXT("CountMapIn"));
		ASSERT_THAT(IsTrue(MapInInvoker.IsValid(), TEXT("CountMapIn should be invokable")));
		if (!MapInInvoker.IsValid())
		{
			return;
		}
		ASSERT_THAT(IsTrue(MapInInvoker.AddParamSlot(ParamProperty, ParamSlot),
			TEXT("CountMapIn should expose TMap<int,FStruct> const ref parameter slot")));
		MapProperty = CastField<FMapProperty>(ParamProperty);
		ASSERT_THAT(IsNotNull(MapProperty, TEXT("TMap<int,FStruct> &in parameter should reflect as FMapProperty")));
		if (ParamSlot == nullptr || MapProperty == nullptr)
		{
			return;
		}
		ASSERT_THAT(IsTrue(AddStructItemToMap(*TestRunner, *MapProperty, ParamSlot, *IDProperty, *TagProperty, 13, 13, FName(TEXT("MapInA")))));
		ASSERT_THAT(IsTrue(AddStructItemToMap(*TestRunner, *MapProperty, ParamSlot, *IDProperty, *TagProperty, 14, 14, FName(TEXT("MapInB")))));
		ASSERT_THAT(AreEqual(2, MapInInvoker.CallAndReturn<int32>(0),
			TEXT("Reflected TMap<int,FStruct> &in parameter should count caller-provided entries")));
		ASSERT_THAT(IsTrue(VerifyByPath<FIntProperty, int32>(*TestRunner, Actor, TEXT("LastMapInCount"), 2,
			TEXT("Reflected TMap<int,FStruct> &in call should update script-side state"))));

		FFunctionInvoker MapOutInvoker(*TestRunner, Actor, TEXT("FillMapOut"));
		ASSERT_THAT(IsTrue(MapOutInvoker.IsValid(), TEXT("FillMapOut should be invokable")));
		if (!MapOutInvoker.IsValid())
		{
			return;
		}
		ASSERT_THAT(IsTrue(MapOutInvoker.AddParamSlot(ParamProperty, ParamSlot),
			TEXT("FillMapOut should expose TMap<int,FStruct> out parameter slot")));
		MapProperty = CastField<FMapProperty>(ParamProperty);
		ASSERT_THAT(IsNotNull(MapProperty, TEXT("TMap<int,FStruct> &out parameter should reflect as FMapProperty")));
		if (ParamSlot == nullptr || MapProperty == nullptr)
		{
			return;
		}
		ASSERT_THAT(IsTrue(MapOutInvoker.Call(), TEXT("FillMapOut should execute through reflection")));
		FScriptMapHelper MapOutHelper(MapProperty, ParamSlot);
		ASSERT_THAT(AreEqual(2, MapOutHelper.Num(), TEXT("Reflected TMap<int,FStruct> &out parameter should write two entries")));
		const FStructProperty* MapValueStructProperty = nullptr;
		const void* MapValueAddress = nullptr;
		ASSERT_THAT(IsTrue(GetMapStructValue(*TestRunner, *MapProperty, ParamSlot, 31, MapValueStructProperty, MapValueAddress)));
		if (MapValueStructProperty == nullptr || MapValueAddress == nullptr)
		{
			return;
		}
		ASSERT_THAT(IsTrue(ExpectStructItemFields(*TestRunner, *IDProperty, *TagProperty, MapValueAddress, 31, FName(TEXT("MapOutB")),
			TEXT("Reflected TMap<int,FStruct> &out second value"))));

		FFunctionInvoker MapInoutInvoker(*TestRunner, Actor, TEXT("MutateMapInout"));
		ASSERT_THAT(IsTrue(MapInoutInvoker.IsValid(), TEXT("MutateMapInout should be invokable")));
		if (!MapInoutInvoker.IsValid())
		{
			return;
		}
		ASSERT_THAT(IsTrue(MapInoutInvoker.AddParamSlot(ParamProperty, ParamSlot),
			TEXT("MutateMapInout should expose TMap<int,FStruct> inout parameter slot")));
		MapProperty = CastField<FMapProperty>(ParamProperty);
		ASSERT_THAT(IsNotNull(MapProperty, TEXT("TMap<int,FStruct> &inout parameter should reflect as FMapProperty")));
		if (ParamSlot == nullptr || MapProperty == nullptr)
		{
			return;
		}
		ASSERT_THAT(IsTrue(AddStructItemToMap(*TestRunner, *MapProperty, ParamSlot, *IDProperty, *TagProperty, 10, 10, FName(TEXT("MapInoutA")))));
		ASSERT_THAT(IsTrue(MapInoutInvoker.Call(), TEXT("MutateMapInout should execute through reflection")));
		FScriptMapHelper MapInoutHelper(MapProperty, ParamSlot);
		ASSERT_THAT(AreEqual(2, MapInoutHelper.Num(), TEXT("Reflected TMap<int,FStruct> &inout parameter should contain two entries")));
		MapValueStructProperty = nullptr;
		MapValueAddress = nullptr;
		ASSERT_THAT(IsTrue(GetMapStructValue(*TestRunner, *MapProperty, ParamSlot, 10, MapValueStructProperty, MapValueAddress)));
		if (MapValueStructProperty == nullptr || MapValueAddress == nullptr)
		{
			return;
		}
		ASSERT_THAT(IsTrue(ExpectStructItemFields(*TestRunner, *IDProperty, *TagProperty, MapValueAddress, 110, FName(TEXT("MapInoutMutated")),
			TEXT("Reflected TMap<int,FStruct> &inout replaced value"))));

		FFunctionInvoker MapReturnInvoker(*TestRunner, Actor, TEXT("ReturnMap"));
		ASSERT_THAT(IsTrue(MapReturnInvoker.IsValid(), TEXT("ReturnMap should be invokable")));
		if (!MapReturnInvoker.IsValid())
		{
			return;
		}
		ASSERT_THAT(IsTrue(MapReturnInvoker.Call(), TEXT("ReturnMap should execute through reflection")));
		UFunction* ReturnMapFunction = Actor->FindFunction(TEXT("ReturnMap"));
		ASSERT_THAT(IsNotNull(ReturnMapFunction, TEXT("ReturnMap should reflect as a UFunction")));
		if (ReturnMapFunction == nullptr)
		{
			return;
		}
		FMapProperty* MapReturnProperty = CastField<FMapProperty>(ReturnMapFunction->GetReturnProperty());
		ASSERT_THAT(IsNotNull(MapReturnProperty, TEXT("TMap<int,FStruct> return should reflect as FMapProperty")));
		if (MapReturnProperty == nullptr)
		{
			return;
		}
		ReturnSlot = MapReturnProperty->ContainerPtrToValuePtr<void>(MapReturnInvoker.GetParamsMemory());
		ASSERT_THAT(IsNotNull(ReturnSlot, TEXT("TMap<int,FStruct> return slot should be readable")));
		if (ReturnSlot == nullptr)
		{
			return;
		}
		FScriptMapHelper MapReturnHelper(MapReturnProperty, ReturnSlot);
		ASSERT_THAT(AreEqual(2, MapReturnHelper.Num(), TEXT("Reflected TMap<int,FStruct> return should contain two entries")));
		MapValueStructProperty = nullptr;
		MapValueAddress = nullptr;
		ASSERT_THAT(IsTrue(GetMapStructValue(*TestRunner, *MapReturnProperty, ReturnSlot, 34, MapValueStructProperty, MapValueAddress)));
		if (MapValueStructProperty == nullptr || MapValueAddress == nullptr)
		{
			return;
		}
		ASSERT_THAT(IsTrue(ExpectStructItemFields(*TestRunner, *IDProperty, *TagProperty, MapValueAddress, 34, FName(TEXT("MapReturnB")),
			TEXT("Reflected TMap<int,FStruct> return second value"))));

		FFunctionInvoker SetValueInvoker(*TestRunner, Actor, TEXT("CountSetValue"));
		ASSERT_THAT(IsTrue(SetValueInvoker.IsValid(), TEXT("CountSetValue should be invokable")));
		if (!SetValueInvoker.IsValid())
		{
			return;
		}
		ASSERT_THAT(IsTrue(SetValueInvoker.AddParamSlot(ParamProperty, ParamSlot),
			TEXT("CountSetValue should expose TSet<FStruct> parameter slot")));
		FSetProperty* SetProperty = CastField<FSetProperty>(ParamProperty);
		ASSERT_THAT(IsNotNull(SetProperty, TEXT("TSet<FStruct> value parameter should reflect as FSetProperty")));
		if (ParamSlot == nullptr || SetProperty == nullptr)
		{
			return;
		}
		ASSERT_THAT(IsTrue(AddStructItemToSet(*TestRunner, *SetProperty, ParamSlot, *IDProperty, *TagProperty, 10, FName(TEXT("SetValueA")))));
		ASSERT_THAT(IsTrue(AddStructItemToSet(*TestRunner, *SetProperty, ParamSlot, *IDProperty, *TagProperty, 11, FName(TEXT("SetValueB")))));
		ASSERT_THAT(AreEqual(2, SetValueInvoker.CallAndReturn<int32>(0),
			TEXT("Reflected TSet<FStruct> by-value parameter should count caller-provided entries")));
		ASSERT_THAT(IsTrue(VerifyByPath<FIntProperty, int32>(*TestRunner, Actor, TEXT("LastSetValueCount"), 2,
			TEXT("Reflected TSet<FStruct> by-value call should update script-side state"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("bSetValuePreserved"), true,
			TEXT("Reflected TSet<FStruct> by-value call should preserve struct fields"))));

		FFunctionInvoker SetInInvoker(*TestRunner, Actor, TEXT("CountSetIn"));
		ASSERT_THAT(IsTrue(SetInInvoker.IsValid(), TEXT("CountSetIn should be invokable")));
		if (!SetInInvoker.IsValid())
		{
			return;
		}
		ASSERT_THAT(IsTrue(SetInInvoker.AddParamSlot(ParamProperty, ParamSlot),
			TEXT("CountSetIn should expose TSet<FStruct> const ref parameter slot")));
		SetProperty = CastField<FSetProperty>(ParamProperty);
		ASSERT_THAT(IsNotNull(SetProperty, TEXT("TSet<FStruct> &in parameter should reflect as FSetProperty")));
		if (ParamSlot == nullptr || SetProperty == nullptr)
		{
			return;
		}
		ASSERT_THAT(IsTrue(AddStructItemToSet(*TestRunner, *SetProperty, ParamSlot, *IDProperty, *TagProperty, 12, FName(TEXT("SetInA")))));
		ASSERT_THAT(IsTrue(AddStructItemToSet(*TestRunner, *SetProperty, ParamSlot, *IDProperty, *TagProperty, 13, FName(TEXT("SetInB")))));
		ASSERT_THAT(AreEqual(2, SetInInvoker.CallAndReturn<int32>(0),
			TEXT("Reflected TSet<FStruct> &in parameter should count caller-provided entries")));
		ASSERT_THAT(IsTrue(VerifyByPath<FIntProperty, int32>(*TestRunner, Actor, TEXT("LastSetInCount"), 2,
			TEXT("Reflected TSet<FStruct> &in call should update script-side state"))));

		FFunctionInvoker SetOutInvoker(*TestRunner, Actor, TEXT("FillSetOut"));
		ASSERT_THAT(IsTrue(SetOutInvoker.IsValid(), TEXT("FillSetOut should be invokable")));
		if (!SetOutInvoker.IsValid())
		{
			return;
		}
		ASSERT_THAT(IsTrue(SetOutInvoker.AddParamSlot(ParamProperty, ParamSlot),
			TEXT("FillSetOut should expose TSet<FStruct> out parameter slot")));
		SetProperty = CastField<FSetProperty>(ParamProperty);
		ASSERT_THAT(IsNotNull(SetProperty, TEXT("TSet<FStruct> &out parameter should reflect as FSetProperty")));
		if (ParamSlot == nullptr || SetProperty == nullptr)
		{
			return;
		}
		ASSERT_THAT(IsTrue(SetOutInvoker.Call(), TEXT("FillSetOut should execute through reflection")));
		FScriptSetHelper SetOutHelper(SetProperty, ParamSlot);
		ASSERT_THAT(AreEqual(2, SetOutHelper.Num(), TEXT("Reflected TSet<FStruct> &out parameter should write two entries")));
		ASSERT_THAT(IsTrue(SetContainsStructItem(*SetProperty, ParamSlot, *IDProperty, *TagProperty, 41, FName(TEXT("SetOutB"))),
			TEXT("Reflected TSet<FStruct> &out should preserve struct fields")));

		FFunctionInvoker SetInoutInvoker(*TestRunner, Actor, TEXT("MutateSetInout"));
		ASSERT_THAT(IsTrue(SetInoutInvoker.IsValid(), TEXT("MutateSetInout should be invokable")));
		if (!SetInoutInvoker.IsValid())
		{
			return;
		}
		ASSERT_THAT(IsTrue(SetInoutInvoker.AddParamSlot(ParamProperty, ParamSlot),
			TEXT("MutateSetInout should expose TSet<FStruct> inout parameter slot")));
		SetProperty = CastField<FSetProperty>(ParamProperty);
		ASSERT_THAT(IsNotNull(SetProperty, TEXT("TSet<FStruct> &inout parameter should reflect as FSetProperty")));
		if (ParamSlot == nullptr || SetProperty == nullptr)
		{
			return;
		}
		ASSERT_THAT(IsTrue(AddStructItemToSet(*TestRunner, *SetProperty, ParamSlot, *IDProperty, *TagProperty, 10, FName(TEXT("SetValueA")))));
		ASSERT_THAT(IsTrue(SetInoutInvoker.Call(), TEXT("MutateSetInout should execute through reflection")));
		FScriptSetHelper SetInoutHelper(SetProperty, ParamSlot);
		ASSERT_THAT(AreEqual(1, SetInoutHelper.Num(), TEXT("Reflected TSet<FStruct> &inout parameter should remove one and add one entry")));
		ASSERT_THAT(IsTrue(SetContainsStructItem(*SetProperty, ParamSlot, *IDProperty, *TagProperty, 42, FName(TEXT("SetInoutAdded"))),
			TEXT("Reflected TSet<FStruct> &inout should preserve added struct fields")));

		FFunctionInvoker SetReturnInvoker(*TestRunner, Actor, TEXT("ReturnSet"));
		ASSERT_THAT(IsTrue(SetReturnInvoker.IsValid(), TEXT("ReturnSet should be invokable")));
		if (!SetReturnInvoker.IsValid())
		{
			return;
		}
		ASSERT_THAT(IsTrue(SetReturnInvoker.Call(), TEXT("ReturnSet should execute through reflection")));
		UFunction* ReturnSetFunction = Actor->FindFunction(TEXT("ReturnSet"));
		ASSERT_THAT(IsNotNull(ReturnSetFunction, TEXT("ReturnSet should reflect as a UFunction")));
		if (ReturnSetFunction == nullptr)
		{
			return;
		}
		FSetProperty* SetReturnProperty = CastField<FSetProperty>(ReturnSetFunction->GetReturnProperty());
		ASSERT_THAT(IsNotNull(SetReturnProperty, TEXT("TSet<FStruct> return should reflect as FSetProperty")));
		if (SetReturnProperty == nullptr)
		{
			return;
		}
		ReturnSlot = SetReturnProperty->ContainerPtrToValuePtr<void>(SetReturnInvoker.GetParamsMemory());
		ASSERT_THAT(IsNotNull(ReturnSlot, TEXT("TSet<FStruct> return slot should be readable")));
		if (ReturnSlot == nullptr)
		{
			return;
		}
		FScriptSetHelper SetReturnHelper(SetReturnProperty, ReturnSlot);
		ASSERT_THAT(AreEqual(2, SetReturnHelper.Num(), TEXT("Reflected TSet<FStruct> return should contain two entries")));
		ASSERT_THAT(IsTrue(SetContainsStructItem(*SetReturnProperty, ReturnSlot, *IDProperty, *TagProperty, 44, FName(TEXT("SetReturnB"))),
			TEXT("Reflected TSet<FStruct> return should preserve struct fields")));
	}

	void UStructKeyContainerParameterAndReturnMatrix()
	{
		FRuntimeLiteralFixture Runtime(*TestRunner);
		const FString Source = TEXT(R"AS(
			USTRUCT(BlueprintType)
			struct FStructContainerKey
			{
				UPROPERTY()
				int ID = 0;

				UPROPERTY()
				FName Tag;

				bool opEquals(const FStructContainerKey& Other) const
				{
					return ID == Other.ID && Tag == Other.Tag;
				}

				uint32 Hash() const
				{
					return uint32(ID * 313) + Tag.GetHash();
				}
			}

			USTRUCT(BlueprintType)
			struct FStructContainerValue
			{
				UPROPERTY()
				int Score = 0;

				UPROPERTY()
				FString Label;
			}

			UCLASS()
			class ACoverageStructKeyContainerMatrixActor : AActor
			{
				UPROPERTY()
				int StructKeyMapValueCount = 0;

				UPROPERTY()
				int StructKeyMapInCount = 0;

				UPROPERTY()
				TMap<FStructContainerKey, int> StructKeyMapInout;

				UPROPERTY()
				TMap<FStructContainerKey, int> StructKeyMapOut;

				UPROPERTY()
				TMap<FStructContainerKey, int> StructKeyMapReturn;

				UPROPERTY()
				bool StructKeyMapValueContains = false;

				UPROPERTY()
				bool StructKeyMapInContains = false;

				UPROPERTY()
				bool StructKeyMapInoutMutated = false;

				UPROPERTY()
				bool StructValueMapReturnContains = false;

				UPROPERTY()
				int StructValueMapReturnScore = 0;

				UPROPERTY()
				int StructSetValueCount = 0;

				UPROPERTY()
				int StructSetInCount = 0;

				UPROPERTY()
				TSet<FStructContainerKey> StructSetInout;

				UPROPERTY()
				TSet<FStructContainerKey> StructSetOut;

				UPROPERTY()
				TSet<FStructContainerKey> StructSetReturn;

				UPROPERTY()
				bool StructSetValueContains = false;

				UPROPERTY()
				bool StructSetInContains = false;

				UPROPERTY()
				bool StructSetInoutMutated = false;

				FStructContainerKey MakeKey(int ID, FName Tag)
				{
					FStructContainerKey Key;
					Key.ID = ID;
					Key.Tag = Tag;
					return Key;
				}

				FStructContainerValue MakeValue(int Score, FString Label)
				{
					FStructContainerValue Value;
					Value.Score = Score;
					Value.Label = Label;
					return Value;
				}

				UFUNCTION(BlueprintCallable)
				int CountStructKeyMapValue(TMap<FStructContainerKey, int> Items)
				{
					StructKeyMapValueCount = Items.Num();
					StructKeyMapValueContains = Items.Contains(MakeKey(11, FName("MapValueB")));
					return StructKeyMapValueCount;
				}

				UFUNCTION(BlueprintCallable)
				int CountStructKeyMapIn(const TMap<FStructContainerKey, int>& Items)
				{
					StructKeyMapInCount = Items.Num();
					StructKeyMapInContains = Items.Contains(MakeKey(13, FName("MapInB")));
					return StructKeyMapInCount;
				}

				UFUNCTION(BlueprintCallable)
				void FillStructKeyMapOut(TMap<FStructContainerKey, int>& Items)
				{
					Items.Add(MakeKey(14, FName("MapOutA")), 114);
					Items.Add(MakeKey(15, FName("MapOutB")), 115);
					StructKeyMapOut = Items;
				}

				UFUNCTION(BlueprintCallable)
				void MutateStructKeyMapInout(TMap<FStructContainerKey, int>& Items)
				{
					FStructContainerKey Existing = MakeKey(20, FName("MapInoutA"));
					Items.Remove(Existing);
					Items.Add(Existing, 220);
					Items.Add(MakeKey(21, FName("MapInoutB")), 221);
					StructKeyMapInout = Items;
					int MutatedValue = 0;
					StructKeyMapInoutMutated = Items.Find(Existing, MutatedValue) && MutatedValue == 220;
				}

				UFUNCTION(BlueprintCallable)
				TMap<FStructContainerKey, int> ReturnStructKeyMap()
				{
					TMap<FStructContainerKey, int> Items;
					Items.Add(MakeKey(30, FName("MapReturnA")), 330);
					Items.Add(MakeKey(31, FName("MapReturnB")), 331);
					return Items;
				}

				UFUNCTION(BlueprintCallable)
				TMap<int, FStructContainerValue> ReturnStructValueMap()
				{
					TMap<int, FStructContainerValue> Items;
					Items.Add(40, MakeValue(440, "MapValueReturnA"));
					Items.Add(41, MakeValue(441, "MapValueReturnB"));

					FStructContainerValue Found;
					StructValueMapReturnContains = Items.Find(41, Found);
					StructValueMapReturnScore = Found.Score;
					return Items;
				}

				UFUNCTION(BlueprintCallable)
				int CountStructSetValue(TSet<FStructContainerKey> Items)
				{
					StructSetValueCount = Items.Num();
					StructSetValueContains = Items.Contains(MakeKey(51, FName("SetValueB")));
					return StructSetValueCount;
				}

				UFUNCTION(BlueprintCallable)
				int CountStructSetIn(const TSet<FStructContainerKey>& Items)
				{
					StructSetInCount = Items.Num();
					StructSetInContains = Items.Contains(MakeKey(53, FName("SetInB")));
					return StructSetInCount;
				}

				UFUNCTION(BlueprintCallable)
				void FillStructSetOut(TSet<FStructContainerKey>& Items)
				{
					Items.Add(MakeKey(54, FName("SetOutA")));
					Items.Add(MakeKey(55, FName("SetOutB")));
					StructSetOut = Items;
				}

				UFUNCTION(BlueprintCallable)
				void MutateStructSetInout(TSet<FStructContainerKey>& Items)
				{
					Items.Remove(MakeKey(60, FName("SetInoutA")));
					Items.Add(MakeKey(61, FName("SetInoutB")));
					StructSetInout = Items;
					StructSetInoutMutated = !Items.Contains(MakeKey(60, FName("SetInoutA"))) && Items.Contains(MakeKey(61, FName("SetInoutB")));
				}

				UFUNCTION(BlueprintCallable)
				TSet<FStructContainerKey> ReturnStructSet()
				{
					TSet<FStructContainerKey> Items;
					Items.Add(MakeKey(70, FName("SetReturnA")));
					Items.Add(MakeKey(71, FName("SetReturnB")));
					return Items;
				}
			}
			)AS");
		UClass* ScriptClass = CompileStructContainerCallsActorClass(Runtime, TEXT("ASCoverageUStructKeyContainerParameterAndReturnMatrix.as"), Source, TEXT("ACoverageStructKeyContainerMatrixActor"));
		ASSERT_THAT(IsNotNull(ScriptClass, TEXT("UStruct key-container matrix actor should compile")));
		if (ScriptClass == nullptr)
		{
			return;
		}

		FActorTestSpawner Spawner;
		Spawner.InitializeGameSubsystems();
		ASSERT_THAT(IsTrue(ScriptClass->IsChildOf(AActor::StaticClass())));
		AActor* Actor = &Spawner.SpawnActorAt<AActor>(FVector::ZeroVector, FRotator::ZeroRotator, FActorSpawnParameters(), ScriptClass);
		ASSERT_THAT(IsNotNull(Actor, TEXT("UStruct key-container matrix actor should spawn")));
		if (Actor == nullptr)
		{
			return;
		}

		FMapProperty* StructKeyMapInoutProperty = FindFProperty<FMapProperty>(ScriptClass, TEXT("StructKeyMapInout"));
		FSetProperty* StructSetInoutProperty = FindFProperty<FSetProperty>(ScriptClass, TEXT("StructSetInout"));
		ASSERT_THAT(IsNotNull(StructKeyMapInoutProperty, TEXT("TMap<FStruct,int> inout storage should reflect")));
		ASSERT_THAT(IsNotNull(StructSetInoutProperty, TEXT("TSet<FStruct> inout storage should reflect")));
		if (StructKeyMapInoutProperty == nullptr || StructSetInoutProperty == nullptr)
		{
			return;
		}

		const FStructProperty* StructKeyProperty = CastField<FStructProperty>(StructKeyMapInoutProperty->KeyProp);
		const FStructProperty* StructSetElementProperty = CastField<FStructProperty>(StructSetInoutProperty->ElementProp);
		ASSERT_THAT(IsNotNull(StructKeyProperty, TEXT("TMap<FStruct,int> key should expose the AS key struct")));
		ASSERT_THAT(IsNotNull(StructSetElementProperty, TEXT("TSet<FStruct> element should expose the AS key struct")));
		if (StructKeyProperty == nullptr || StructKeyProperty->Struct == nullptr
			|| StructSetElementProperty == nullptr || StructSetElementProperty->Struct == nullptr)
		{
			return;
		}
		ASSERT_THAT(AreEqual(StructKeyProperty->Struct, StructSetElementProperty->Struct,
			TEXT("TMap key and TSet element should share the same generated AS UScriptStruct")));
		if (StructKeyProperty->Struct != StructSetElementProperty->Struct)
		{
			return;
		}

		FIntProperty* IDProperty = FindFProperty<FIntProperty>(StructKeyProperty->Struct, TEXT("ID"));
		FNameProperty* TagProperty = FindFProperty<FNameProperty>(StructKeyProperty->Struct, TEXT("Tag"));
		ASSERT_THAT(IsNotNull(IDProperty, TEXT("Hashable key struct should expose ID")));
		ASSERT_THAT(IsNotNull(TagProperty, TEXT("Hashable key struct should expose Tag")));
		if (IDProperty == nullptr || TagProperty == nullptr)
		{
			return;
		}

		FFunctionInvoker MapValueInvoker(*TestRunner, Actor, TEXT("CountStructKeyMapValue"));
		ASSERT_THAT(IsTrue(MapValueInvoker.IsValid(), TEXT("CountStructKeyMapValue should be invokable")));
		if (!MapValueInvoker.IsValid())
		{
			return;
		}
		FProperty* ParamProperty = nullptr;
		void* ParamSlot = nullptr;
		ASSERT_THAT(IsTrue(MapValueInvoker.AddParamSlot(ParamProperty, ParamSlot),
			TEXT("CountStructKeyMapValue should expose TMap<FStruct,int> parameter slot")));
		FMapProperty* MapProperty = CastField<FMapProperty>(ParamProperty);
		ASSERT_THAT(IsNotNull(MapProperty, TEXT("TMap<FStruct,int> value parameter should reflect as FMapProperty")));
		FStructProperty* MapKeyParameterProperty = MapProperty != nullptr ? CastField<FStructProperty>(MapProperty->KeyProp) : nullptr;
		ASSERT_THAT(IsNotNull(MapKeyParameterProperty, TEXT("TMap<FStruct,int> value parameter key should be FStructProperty")));
		if (ParamSlot == nullptr || MapProperty == nullptr || MapKeyParameterProperty == nullptr)
		{
			return;
		}
		ASSERT_THAT(AreEqual(StructKeyProperty->Struct, MapKeyParameterProperty->Struct,
			TEXT("TMap<FStruct,int> value parameter key should use the same generated AS struct")));
		if (MapKeyParameterProperty == nullptr || MapKeyParameterProperty->Struct != StructKeyProperty->Struct)
		{
			return;
		}
		ASSERT_THAT(IsTrue(AddStructKeyToIntMap(*TestRunner, *MapProperty, ParamSlot, *IDProperty, *TagProperty, 10, FName(TEXT("MapValueA")), 110)));
		ASSERT_THAT(IsTrue(AddStructKeyToIntMap(*TestRunner, *MapProperty, ParamSlot, *IDProperty, *TagProperty, 11, FName(TEXT("MapValueB")), 111)));
		ASSERT_THAT(AreEqual(2, MapValueInvoker.CallAndReturn<int32>(0),
			TEXT("Reflected TMap<FStruct,int> by-value parameter should count caller-provided entries")));
		ASSERT_THAT(IsTrue(VerifyByPath<FIntProperty, int32>(*TestRunner, Actor, TEXT("StructKeyMapValueCount"), 2,
			TEXT("TMap<FStruct,int> by-value call should update script-side count"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("StructKeyMapValueContains"), true,
			TEXT("TMap<FStruct,int> by-value call should preserve hashable struct keys"))));

		FFunctionInvoker MapInInvoker(*TestRunner, Actor, TEXT("CountStructKeyMapIn"));
		ASSERT_THAT(IsTrue(MapInInvoker.IsValid(), TEXT("CountStructKeyMapIn should be invokable")));
		if (!MapInInvoker.IsValid())
		{
			return;
		}
		ASSERT_THAT(IsTrue(MapInInvoker.AddParamSlot(ParamProperty, ParamSlot),
			TEXT("CountStructKeyMapIn should expose TMap<FStruct,int> const ref parameter slot")));
		MapProperty = CastField<FMapProperty>(ParamProperty);
		ASSERT_THAT(IsNotNull(MapProperty, TEXT("TMap<FStruct,int> &in parameter should reflect as FMapProperty")));
		if (ParamSlot == nullptr || MapProperty == nullptr)
		{
			return;
		}
		ASSERT_THAT(IsTrue(AddStructKeyToIntMap(*TestRunner, *MapProperty, ParamSlot, *IDProperty, *TagProperty, 12, FName(TEXT("MapInA")), 112)));
		ASSERT_THAT(IsTrue(AddStructKeyToIntMap(*TestRunner, *MapProperty, ParamSlot, *IDProperty, *TagProperty, 13, FName(TEXT("MapInB")), 113)));
		ASSERT_THAT(AreEqual(2, MapInInvoker.CallAndReturn<int32>(0),
			TEXT("Reflected TMap<FStruct,int> &in parameter should count caller-provided entries")));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("StructKeyMapInContains"), true,
			TEXT("TMap<FStruct,int> &in call should preserve hashable struct keys"))));

		FFunctionInvoker MapOutInvoker(*TestRunner, Actor, TEXT("FillStructKeyMapOut"));
		ASSERT_THAT(IsTrue(MapOutInvoker.IsValid(), TEXT("FillStructKeyMapOut should be invokable")));
		if (!MapOutInvoker.IsValid())
		{
			return;
		}
		ASSERT_THAT(IsTrue(MapOutInvoker.AddParamSlot(ParamProperty, ParamSlot),
			TEXT("FillStructKeyMapOut should expose TMap<FStruct,int> out parameter slot")));
		MapProperty = CastField<FMapProperty>(ParamProperty);
		ASSERT_THAT(IsNotNull(MapProperty, TEXT("TMap<FStruct,int> &out parameter should reflect as FMapProperty")));
		if (ParamSlot == nullptr || MapProperty == nullptr)
		{
			return;
		}
		ASSERT_THAT(IsTrue(MapOutInvoker.Call(), TEXT("FillStructKeyMapOut should execute through reflection")));
		FScriptMapHelper MapOutHelper(MapProperty, ParamSlot);
		ASSERT_THAT(AreEqual(2, MapOutHelper.Num(), TEXT("TMap<FStruct,int> &out should write two entries")));
		int32 OutFoundIntValue = 0;
		ASSERT_THAT(IsTrue(GetIntMapValueByStructKey(*TestRunner, *MapProperty, ParamSlot, *IDProperty, *TagProperty, 15, FName(TEXT("MapOutB")), OutFoundIntValue)));
		ASSERT_THAT(AreEqual(115, OutFoundIntValue, TEXT("TMap<FStruct,int> &out should preserve hashable struct keys")));
		int32 OutCount = 0;
		ASSERT_THAT(IsTrue(GetMapNumByPath(*TestRunner, Actor, TEXT("StructKeyMapOut"), OutCount),
			TEXT("TMap<FStruct,int> &out should be assignable to script-side storage")));
		ASSERT_THAT(AreEqual(2, OutCount, TEXT("TMap<FStruct,int> &out storage should contain two entries")));

		FFunctionInvoker MapInoutInvoker(*TestRunner, Actor, TEXT("MutateStructKeyMapInout"));
		ASSERT_THAT(IsTrue(MapInoutInvoker.IsValid(), TEXT("MutateStructKeyMapInout should be invokable")));
		if (!MapInoutInvoker.IsValid())
		{
			return;
		}
		ASSERT_THAT(IsTrue(MapInoutInvoker.AddParamSlot(ParamProperty, ParamSlot),
			TEXT("MutateStructKeyMapInout should expose TMap<FStruct,int> inout parameter slot")));
		MapProperty = CastField<FMapProperty>(ParamProperty);
		ASSERT_THAT(IsNotNull(MapProperty, TEXT("TMap<FStruct,int> &inout parameter should reflect as FMapProperty")));
		if (ParamSlot == nullptr || MapProperty == nullptr)
		{
			return;
		}
		ASSERT_THAT(IsTrue(AddStructKeyToIntMap(*TestRunner, *MapProperty, ParamSlot, *IDProperty, *TagProperty, 20, FName(TEXT("MapInoutA")), 120)));
		ASSERT_THAT(IsTrue(MapInoutInvoker.Call(), TEXT("MutateStructKeyMapInout should execute through reflection")));
		FScriptMapHelper MapInoutHelper(MapProperty, ParamSlot);
		ASSERT_THAT(AreEqual(2, MapInoutHelper.Num(), TEXT("TMap<FStruct,int> &inout should add one entry")));
		int32 FoundIntValue = 0;
		ASSERT_THAT(IsTrue(GetIntMapValueByStructKey(*TestRunner, *MapProperty, ParamSlot, *IDProperty, *TagProperty, 20, FName(TEXT("MapInoutA")), FoundIntValue)));
		ASSERT_THAT(AreEqual(220, FoundIntValue, TEXT("TMap<FStruct,int> &inout should mutate existing struct-key value")));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("StructKeyMapInoutMutated"), true,
			TEXT("TMap<FStruct,int> &inout call should update script-side state"))));

		FFunctionInvoker MapReturnInvoker(*TestRunner, Actor, TEXT("ReturnStructKeyMap"));
		ASSERT_THAT(IsTrue(MapReturnInvoker.IsValid(), TEXT("ReturnStructKeyMap should be invokable")));
		if (!MapReturnInvoker.IsValid())
		{
			return;
		}
		ASSERT_THAT(IsTrue(MapReturnInvoker.Call(), TEXT("ReturnStructKeyMap should execute through reflection")));
		UFunction* ReturnMapFunction = Actor->FindFunction(TEXT("ReturnStructKeyMap"));
		ASSERT_THAT(IsNotNull(ReturnMapFunction, TEXT("ReturnStructKeyMap should reflect as a UFunction")));
		if (ReturnMapFunction == nullptr)
		{
			return;
		}
		FMapProperty* MapReturnProperty = CastField<FMapProperty>(ReturnMapFunction->GetReturnProperty());
		ASSERT_THAT(IsNotNull(MapReturnProperty, TEXT("TMap<FStruct,int> return should reflect as FMapProperty")));
		if (MapReturnProperty == nullptr)
		{
			return;
		}
		void* ReturnSlot = MapReturnProperty->ContainerPtrToValuePtr<void>(MapReturnInvoker.GetParamsMemory());
		ASSERT_THAT(IsNotNull(ReturnSlot, TEXT("TMap<FStruct,int> return slot should be readable")));
		if (ReturnSlot == nullptr)
		{
			return;
		}
		FScriptMapHelper MapReturnHelper(MapReturnProperty, ReturnSlot);
		ASSERT_THAT(AreEqual(2, MapReturnHelper.Num(), TEXT("TMap<FStruct,int> return should contain two entries")));
		FoundIntValue = 0;
		ASSERT_THAT(IsTrue(GetIntMapValueByStructKey(*TestRunner, *MapReturnProperty, ReturnSlot, *IDProperty, *TagProperty, 31, FName(TEXT("MapReturnB")), FoundIntValue)));
		ASSERT_THAT(AreEqual(331, FoundIntValue, TEXT("TMap<FStruct,int> return should preserve hashable struct keys")));

		FFunctionInvoker StructValueMapReturnInvoker(*TestRunner, Actor, TEXT("ReturnStructValueMap"));
		ASSERT_THAT(IsTrue(StructValueMapReturnInvoker.IsValid(), TEXT("ReturnStructValueMap should be invokable")));
		if (!StructValueMapReturnInvoker.IsValid())
		{
			return;
		}
		ASSERT_THAT(IsTrue(StructValueMapReturnInvoker.Call(), TEXT("ReturnStructValueMap should execute through reflection")));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("StructValueMapReturnContains"), true,
			TEXT("TMap<int,FStruct> return function should preserve script-side Find behavior"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FIntProperty, int32>(*TestRunner, Actor, TEXT("StructValueMapReturnScore"), 441,
			TEXT("TMap<int,FStruct> return function should preserve struct value fields"))));

		FFunctionInvoker SetValueInvoker(*TestRunner, Actor, TEXT("CountStructSetValue"));
		ASSERT_THAT(IsTrue(SetValueInvoker.IsValid(), TEXT("CountStructSetValue should be invokable")));
		if (!SetValueInvoker.IsValid())
		{
			return;
		}
		ASSERT_THAT(IsTrue(SetValueInvoker.AddParamSlot(ParamProperty, ParamSlot),
			TEXT("CountStructSetValue should expose TSet<FStruct> parameter slot")));
		FSetProperty* SetProperty = CastField<FSetProperty>(ParamProperty);
		ASSERT_THAT(IsNotNull(SetProperty, TEXT("TSet<FStruct> value parameter should reflect as FSetProperty")));
		if (ParamSlot == nullptr || SetProperty == nullptr)
		{
			return;
		}
		ASSERT_THAT(IsTrue(AddStructItemToSet(*TestRunner, *SetProperty, ParamSlot, *IDProperty, *TagProperty, 50, FName(TEXT("SetValueA")))));
		ASSERT_THAT(IsTrue(AddStructItemToSet(*TestRunner, *SetProperty, ParamSlot, *IDProperty, *TagProperty, 51, FName(TEXT("SetValueB")))));
		ASSERT_THAT(AreEqual(2, SetValueInvoker.CallAndReturn<int32>(0),
			TEXT("Reflected TSet<FStruct> by-value parameter should count caller-provided entries")));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("StructSetValueContains"), true,
			TEXT("TSet<FStruct> by-value call should preserve hashable struct elements"))));

		FFunctionInvoker SetInInvoker(*TestRunner, Actor, TEXT("CountStructSetIn"));
		ASSERT_THAT(IsTrue(SetInInvoker.IsValid(), TEXT("CountStructSetIn should be invokable")));
		if (!SetInInvoker.IsValid())
		{
			return;
		}
		ASSERT_THAT(IsTrue(SetInInvoker.AddParamSlot(ParamProperty, ParamSlot),
			TEXT("CountStructSetIn should expose TSet<FStruct> const ref parameter slot")));
		SetProperty = CastField<FSetProperty>(ParamProperty);
		ASSERT_THAT(IsNotNull(SetProperty, TEXT("TSet<FStruct> &in parameter should reflect as FSetProperty")));
		if (ParamSlot == nullptr || SetProperty == nullptr)
		{
			return;
		}
		ASSERT_THAT(IsTrue(AddStructItemToSet(*TestRunner, *SetProperty, ParamSlot, *IDProperty, *TagProperty, 52, FName(TEXT("SetInA")))));
		ASSERT_THAT(IsTrue(AddStructItemToSet(*TestRunner, *SetProperty, ParamSlot, *IDProperty, *TagProperty, 53, FName(TEXT("SetInB")))));
		ASSERT_THAT(AreEqual(2, SetInInvoker.CallAndReturn<int32>(0),
			TEXT("Reflected TSet<FStruct> &in parameter should count caller-provided entries")));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("StructSetInContains"), true,
			TEXT("TSet<FStruct> &in call should preserve hashable struct elements"))));

		FFunctionInvoker SetOutInvoker(*TestRunner, Actor, TEXT("FillStructSetOut"));
		ASSERT_THAT(IsTrue(SetOutInvoker.IsValid(), TEXT("FillStructSetOut should be invokable")));
		if (!SetOutInvoker.IsValid())
		{
			return;
		}
		ASSERT_THAT(IsTrue(SetOutInvoker.AddParamSlot(ParamProperty, ParamSlot),
			TEXT("FillStructSetOut should expose TSet<FStruct> out parameter slot")));
		SetProperty = CastField<FSetProperty>(ParamProperty);
		ASSERT_THAT(IsNotNull(SetProperty, TEXT("TSet<FStruct> &out parameter should reflect as FSetProperty")));
		if (ParamSlot == nullptr || SetProperty == nullptr)
		{
			return;
		}
		ASSERT_THAT(IsTrue(SetOutInvoker.Call(), TEXT("FillStructSetOut should execute through reflection")));
		FScriptSetHelper SetOutHelper(SetProperty, ParamSlot);
		ASSERT_THAT(AreEqual(2, SetOutHelper.Num(), TEXT("TSet<FStruct> &out should write two entries")));
		ASSERT_THAT(IsTrue(SetContainsStructItem(*SetProperty, ParamSlot, *IDProperty, *TagProperty, 55, FName(TEXT("SetOutB"))),
			TEXT("TSet<FStruct> &out should preserve hashable struct elements")));
		int32 SetOutCount = 0;
		ASSERT_THAT(IsTrue(GetSetNumByPath(*TestRunner, Actor, TEXT("StructSetOut"), SetOutCount),
			TEXT("TSet<FStruct> &out should be assignable to script-side storage")));
		ASSERT_THAT(AreEqual(2, SetOutCount, TEXT("TSet<FStruct> &out storage should contain two entries")));

		FFunctionInvoker SetInoutInvoker(*TestRunner, Actor, TEXT("MutateStructSetInout"));
		ASSERT_THAT(IsTrue(SetInoutInvoker.IsValid(), TEXT("MutateStructSetInout should be invokable")));
		if (!SetInoutInvoker.IsValid())
		{
			return;
		}
		ASSERT_THAT(IsTrue(SetInoutInvoker.AddParamSlot(ParamProperty, ParamSlot),
			TEXT("MutateStructSetInout should expose TSet<FStruct> inout parameter slot")));
		SetProperty = CastField<FSetProperty>(ParamProperty);
		ASSERT_THAT(IsNotNull(SetProperty, TEXT("TSet<FStruct> &inout parameter should reflect as FSetProperty")));
		if (ParamSlot == nullptr || SetProperty == nullptr)
		{
			return;
		}
		ASSERT_THAT(IsTrue(AddStructItemToSet(*TestRunner, *SetProperty, ParamSlot, *IDProperty, *TagProperty, 60, FName(TEXT("SetInoutA")))));
		ASSERT_THAT(IsTrue(SetInoutInvoker.Call(), TEXT("MutateStructSetInout should execute through reflection")));
		FScriptSetHelper SetInoutHelper(SetProperty, ParamSlot);
		ASSERT_THAT(AreEqual(1, SetInoutHelper.Num(), TEXT("TSet<FStruct> &inout should remove one and add one entry")));
		ASSERT_THAT(IsTrue(SetContainsStructItem(*SetProperty, ParamSlot, *IDProperty, *TagProperty, 61, FName(TEXT("SetInoutB"))),
			TEXT("TSet<FStruct> &inout should preserve added struct element")));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("StructSetInoutMutated"), true,
			TEXT("TSet<FStruct> &inout call should update script-side state"))));

		FFunctionInvoker SetReturnInvoker(*TestRunner, Actor, TEXT("ReturnStructSet"));
		ASSERT_THAT(IsTrue(SetReturnInvoker.IsValid(), TEXT("ReturnStructSet should be invokable")));
		if (!SetReturnInvoker.IsValid())
		{
			return;
		}
		ASSERT_THAT(IsTrue(SetReturnInvoker.Call(), TEXT("ReturnStructSet should execute through reflection")));
		UFunction* ReturnSetFunction = Actor->FindFunction(TEXT("ReturnStructSet"));
		ASSERT_THAT(IsNotNull(ReturnSetFunction, TEXT("ReturnStructSet should reflect as a UFunction")));
		if (ReturnSetFunction == nullptr)
		{
			return;
		}
		FSetProperty* SetReturnProperty = CastField<FSetProperty>(ReturnSetFunction->GetReturnProperty());
		ASSERT_THAT(IsNotNull(SetReturnProperty, TEXT("TSet<FStruct> return should reflect as FSetProperty")));
		if (SetReturnProperty == nullptr)
		{
			return;
		}
		ReturnSlot = SetReturnProperty->ContainerPtrToValuePtr<void>(SetReturnInvoker.GetParamsMemory());
		ASSERT_THAT(IsNotNull(ReturnSlot, TEXT("TSet<FStruct> return slot should be readable")));
		if (ReturnSlot == nullptr)
		{
			return;
		}
		FScriptSetHelper SetReturnHelper(SetReturnProperty, ReturnSlot);
		ASSERT_THAT(AreEqual(2, SetReturnHelper.Num(), TEXT("TSet<FStruct> return should contain two entries")));
		ASSERT_THAT(IsTrue(SetContainsStructItem(*SetReturnProperty, ReturnSlot, *IDProperty, *TagProperty, 71, FName(TEXT("SetReturnB"))),
			TEXT("TSet<FStruct> return should preserve hashable struct elements")));
	}
};

TEST_CASE("AngelscriptBind.Game.UStructContainerCallsCoverage.UStructReflectedContainerParameterInvocation", "[Game][UStructContainerCallsCoverage]")
{
	FBindFixture_RuntimeUStructContainerCallsCoverageTests_UStructContainerCallsCoverage_0 FixtureInstance;
	FixtureInstance.UStructReflectedContainerParameterInvocation();
}
TEST_CASE("AngelscriptBind.Game.UStructContainerCallsCoverage.UStructKeyContainerParameterAndReturnMatrix", "[Game][UStructContainerCallsCoverage]")
{
	FBindFixture_RuntimeUStructContainerCallsCoverageTests_UStructContainerCallsCoverage_0 FixtureInstance;
	FixtureInstance.UStructKeyContainerParameterAndReturnMatrix();
}


#endif
