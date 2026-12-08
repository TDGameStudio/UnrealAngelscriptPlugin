#include "CQTest.h"
#include "RuntimePreprocessorTestUtils.h"
#include "UObject/PropertyOptional.h"
#include "RuntimeStructMemberTestAccess.h"
#include "RuntimeTestPropertyPaths.h"
#include "Components/ActorTestSpawner.h"
#include "GameFramework/Actor.h"

#if WITH_EDITOR && WITH_ANGELSCRIPT_TESTS && WITH_DEV_AUTOMATION_TESTS

using namespace AngelscriptPreprocessorTestUtils;
using namespace AngelscriptStructMemberAccess;
using namespace AngelscriptTestPropertyPaths;

TEST_CLASS_WITH_FLAGS(UStructStorageCoverage, "Angelscript.UnitTest.Runtime",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
{
	static UClass* CompileStructStorageActorClass(FRuntimeLiteralFixture& Runtime, const TCHAR* File, const FString& Source, const TCHAR* Name)
	{
		FCompileObservation Observation;
		const FName ModuleName(*FPaths::GetBaseFilename(File));
		return Runtime.Compile(ModuleName, File, Source, Observation) ? Runtime.CompiledOwner->FindScriptClass(Name) : nullptr;
	}

	static bool BeginStructStorageActorPlay(FRuntimeLiteralFixture& Runtime, AActor& Actor)
	{
		auto* Owner = FAngelscriptEngine::TryGetByScriptEngine(Runtime.CompiledOwner->GetScriptEngine());
		if (!Runtime.Test.TestNotNull(TEXT("Find the Runtime for actor BeginPlay"), Owner)) return false;
		FAngelscriptEngineScope Scope(*Owner, &Actor);
		if (!Actor.HasActorBegunPlay()) Actor.DispatchBeginPlay();
		return Actor.HasActorBegunPlay();
	}

	using FScriptFloatProperty = FDoubleProperty;

	using FScriptFloatValue = double;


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

inline bool GetOptionalIsSetByPath(FAutomationTestBase& Test, UObject* Object, FStringView Path, bool& OutIsSet)
{
	FPropertyBindingPathIndirection Leaf;
	if (!ResolvePathOnObject(Test, Object, Path, Leaf))
	{
		return false;
	}

	const FOptionalProperty* OptProp = CastField<const FOptionalProperty>(Leaf.GetProperty());
	if (!Test.TestNotNull(
			*FString::Printf(TEXT("Property '%.*s' should be a TOptional"), Path.Len(), Path.GetData()),
			OptProp))
	{
		return false;
	}

	OutIsSet = OptProp->IsSet(Leaf.GetPropertyAddress());
	return true;
}

	template <typename KeyPropertyType, typename KeyValueType>
	static bool GetMapStructValueByPath(
		FAutomationTestBase& Test,
		UObject* Object,
		FStringView Path,
		const KeyValueType& Key,
		const FStructProperty*& OutStructProperty,
		const void*& OutValueAddress)
	{
		FPropertyBindingPathIndirection Leaf;
		if (!ResolvePathOnObject(Test, Object, Path, Leaf))
		{
			return false;
		}

		const FMapProperty* MapProperty = CastField<const FMapProperty>(Leaf.GetProperty());
		if (!ExpectNotNull(Test,
				*FString::Printf(TEXT("Property '%.*s' should be a TMap"), Path.Len(), Path.GetData()),
				MapProperty))
		{
			return false;
		}

		const KeyPropertyType* KeyProperty = CastField<const KeyPropertyType>(MapProperty->KeyProp);
		if (!ExpectNotNull(Test,
				*FString::Printf(TEXT("TMap key property at '%.*s' should match the expected FProperty type"), Path.Len(), Path.GetData()),
				KeyProperty))
		{
			return false;
		}

		OutStructProperty = CastField<const FStructProperty>(MapProperty->ValueProp);
		if (!ExpectNotNull(Test,
				*FString::Printf(TEXT("TMap value property at '%.*s' should be FStructProperty"), Path.Len(), Path.GetData()),
				OutStructProperty))
		{
			return false;
		}

		FScriptMapHelper Helper(MapProperty, Leaf.GetPropertyAddress());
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

		FailTest(Test, FString::Printf(
			TEXT("TMap at '%.*s' does not contain the expected key"),
			Path.Len(), Path.GetData()));
		return false;
	}

	static bool GetMapStructValueByPath(
		FAutomationTestBase& Test,
		UObject* Object,
		FStringView Path,
		int32 Key,
		const FStructProperty*& OutStructProperty,
		const void*& OutValueAddress)
	{
		return GetMapStructValueByPath<FIntProperty, int32>(
			Test,
			Object,
			Path,
			Key,
			OutStructProperty,
			OutValueAddress);
	}

	TEST_METHOD(UStructOptionalAndSpecifierCombinations)
	{
		FRuntimeLiteralFixture Runtime(*TestRunner);
		const FString Source = TEXT(R"AS(
			USTRUCT(BlueprintType)
			struct FStructOptionalPayload
			{
				UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Coverage|OptionalStruct")
				int ReadOnlyEditable = 5;

				UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Coverage|OptionalStruct")
				FString EditableLabel = "DefaultLabel";
			}

			USTRUCT(BlueprintType)
			struct FStructOptionalOwner
			{
				UPROPERTY(EditAnywhere, BlueprintReadWrite)
				TOptional<FStructOptionalPayload> SetPayload;

				UPROPERTY(EditAnywhere, BlueprintReadOnly)
				TOptional<FStructOptionalPayload> EmptyPayload;
			}

			UCLASS()
			class ACoverageStructOptionalSpecifierActor : AActor
			{
				UPROPERTY()
				FStructOptionalOwner Data;

				UFUNCTION(BlueprintOverride)
				void BeginPlay()
				{
					FStructOptionalPayload Payload;
					Payload.ReadOnlyEditable = 42;
					Payload.EditableLabel = "OptionalLabel";
					Data.SetPayload = Payload;
				}
			}
			)AS");
		UClass* ScriptClass = CompileStructStorageActorClass(Runtime, TEXT("ASCoverageUStructOptionalAndSpecifierCombinations.as"), Source, TEXT("ACoverageStructOptionalSpecifierActor"));
		ASSERT_THAT(IsNotNull(ScriptClass, TEXT("UStruct optional/specifier actor should compile")));
		if (ScriptClass == nullptr)
		{
			return;
		}

		FStructProperty* DataProperty = FindFProperty<FStructProperty>(ScriptClass, TEXT("Data"));
		ASSERT_THAT(IsNotNull(DataProperty, TEXT("Data should reflect as a struct property")));
		if (DataProperty == nullptr || DataProperty->Struct == nullptr)
		{
			return;
		}

		FOptionalProperty* SetPayloadProperty = FindFProperty<FOptionalProperty>(DataProperty->Struct, TEXT("SetPayload"));
		FOptionalProperty* EmptyPayloadProperty = FindFProperty<FOptionalProperty>(DataProperty->Struct, TEXT("EmptyPayload"));
		ASSERT_THAT(IsNotNull(SetPayloadProperty, TEXT("TOptional<FStruct> set field should reflect as FOptionalProperty")));
		ASSERT_THAT(IsNotNull(EmptyPayloadProperty, TEXT("TOptional<FStruct> empty field should reflect as FOptionalProperty")));
		if (SetPayloadProperty == nullptr || EmptyPayloadProperty == nullptr)
		{
			return;
		}

		FStructProperty* SetPayloadInner = CastField<FStructProperty>(SetPayloadProperty->GetValueProperty());
		ASSERT_THAT(IsNotNull(SetPayloadInner, TEXT("TOptional<FStruct> inner value should reflect as FStructProperty")));
		if (SetPayloadInner == nullptr || SetPayloadInner->Struct == nullptr)
		{
			return;
		}

		FIntProperty* ReadOnlyEditableProperty = FindFProperty<FIntProperty>(SetPayloadInner->Struct, TEXT("ReadOnlyEditable"));
		FStrProperty* EditableLabelProperty = FindFProperty<FStrProperty>(SetPayloadInner->Struct, TEXT("EditableLabel"));
		ASSERT_THAT(IsNotNull(ReadOnlyEditableProperty, TEXT("Optional payload int member should reflect")));
		ASSERT_THAT(IsNotNull(EditableLabelProperty, TEXT("Optional payload string member should reflect")));
		if (ReadOnlyEditableProperty == nullptr || EditableLabelProperty == nullptr)
		{
			return;
		}

		ASSERT_THAT(IsTrue(ReadOnlyEditableProperty->HasAnyPropertyFlags(CPF_Edit),
			TEXT("EditAnywhere inside optional USTRUCT payload should set CPF_Edit")));
		ASSERT_THAT(IsTrue(ReadOnlyEditableProperty->HasAnyPropertyFlags(CPF_BlueprintVisible),
			TEXT("BlueprintReadOnly inside optional USTRUCT payload should set CPF_BlueprintVisible")));
		ASSERT_THAT(IsTrue(ReadOnlyEditableProperty->HasAnyPropertyFlags(CPF_BlueprintReadOnly),
			TEXT("BlueprintReadOnly inside optional USTRUCT payload should set CPF_BlueprintReadOnly")));
		ASSERT_THAT(IsTrue(EditableLabelProperty->HasAnyPropertyFlags(CPF_Edit),
			TEXT("EditAnywhere+BlueprintReadWrite inside optional USTRUCT payload should set CPF_Edit")));
		ASSERT_THAT(IsTrue(EditableLabelProperty->HasAnyPropertyFlags(CPF_BlueprintVisible),
			TEXT("BlueprintReadWrite inside optional USTRUCT payload should set CPF_BlueprintVisible")));
		ASSERT_THAT(IsFalse(EditableLabelProperty->HasAnyPropertyFlags(CPF_BlueprintReadOnly),
			TEXT("BlueprintReadWrite inside optional USTRUCT payload should not set CPF_BlueprintReadOnly")));
		ASSERT_THAT(AreEqual(FString(TEXT("Coverage|OptionalStruct")), ReadOnlyEditableProperty->GetMetaData(TEXT("Category")),
			TEXT("Category metadata should round-trip inside optional USTRUCT payload")));

		FActorTestSpawner Spawner;
		Spawner.InitializeGameSubsystems();
		ASSERT_THAT(IsTrue(ScriptClass->IsChildOf(AActor::StaticClass())));
		AActor* Actor = &Spawner.SpawnActorAt<AActor>(FVector::ZeroVector, FRotator::ZeroRotator, FActorSpawnParameters(), ScriptClass);
		ASSERT_THAT(IsNotNull(Actor, TEXT("UStruct optional/specifier actor should spawn")));
		if (Actor == nullptr)
		{
			return;
		}
		ASSERT_THAT(IsTrue(BeginStructStorageActorPlay(Runtime, *Actor)));

		bool bIsSet = false;
		ASSERT_THAT(IsTrue(GetOptionalIsSetByPath(*TestRunner, Actor, TEXT("Data.SetPayload"), bIsSet),
			TEXT("Set TOptional<FStruct> should be inspectable")));
		ASSERT_THAT(IsTrue(bIsSet, TEXT("Assigned TOptional<FStruct> should report IsSet=true")));

		ASSERT_THAT(IsTrue(GetOptionalIsSetByPath(*TestRunner, Actor, TEXT("Data.EmptyPayload"), bIsSet),
			TEXT("Empty TOptional<FStruct> should be inspectable")));
		ASSERT_THAT(IsFalse(bIsSet, TEXT("Unassigned TOptional<FStruct> should report IsSet=false")));

		FPropertyBindingPathIndirection Leaf;
		ASSERT_THAT(IsTrue(ResolvePathOnObject(*TestRunner, Actor, TEXT("Data.SetPayload"), Leaf),
			TEXT("Set TOptional<FStruct> path should resolve")));
		if (Leaf.GetPropertyAddress() == nullptr)
		{
			return;
		}

		const void* PayloadAddress = SetPayloadProperty->GetValuePointerForRead(Leaf.GetPropertyAddress());
		ASSERT_THAT(IsNotNull(PayloadAddress, TEXT("Set TOptional<FStruct> should expose inner value memory")));
		if (PayloadAddress == nullptr)
		{
			return;
		}

		ASSERT_THAT(AreEqual(42, ReadOnlyEditableProperty->GetPropertyValue_InContainer(PayloadAddress),
			TEXT("TOptional<FStruct> should preserve nested int member values")));
		ASSERT_THAT(AreEqual(FString(TEXT("OptionalLabel")), EditableLabelProperty->GetPropertyValue_InContainer(PayloadAddress),
			TEXT("TOptional<FStruct> should preserve nested string member values")));
	}

	TEST_METHOD(UStructInContainers)
	{
		FRuntimeLiteralFixture Runtime(*TestRunner);
		const FString Source = TEXT(R"AS(
			USTRUCT()
			struct FItemStruct
			{
				UPROPERTY()
				int ItemID = 0;

				UPROPERTY()
				FString ItemName;

				UPROPERTY()
				float Weight = 0.0f;

				bool opEquals(const FItemStruct& Other) const
				{
					return ItemID == Other.ItemID;
				}

				int opCmp(const FItemStruct& Other) const
				{
					if (ItemID < Other.ItemID) return -1;
					if (ItemID > Other.ItemID) return 1;
					return 0;
				}
			}

			UCLASS()
			class ACoverageStructContainerActor : AActor
			{
				UPROPERTY()
				TArray<FItemStruct> ItemArray;

				UPROPERTY()
				TMap<int, FItemStruct> IDToItemMap;

				UPROPERTY()
				TMap<FString, FItemStruct> NameToItemMap;

				UFUNCTION(BlueprintOverride)
				void BeginPlay()
				{
					// Populate TArray<FStruct>
					FItemStruct Item1;
					Item1.ItemID = 1;
					Item1.ItemName = "Sword";
					Item1.Weight = 5.0f;
					ItemArray.Add(Item1);

					FItemStruct Item2;
					Item2.ItemID = 2;
					Item2.ItemName = "Shield";
					Item2.Weight = 10.0f;
					ItemArray.Add(Item2);

					FItemStruct Item3;
					Item3.ItemID = 3;
					Item3.ItemName = "Potion";
					Item3.Weight = 0.5f;
					ItemArray.Add(Item3);

					// Populate TMap<int, FStruct>
					IDToItemMap.Add(1, Item1);
					IDToItemMap.Add(2, Item2);
					IDToItemMap.Add(3, Item3);

					// Populate TMap<FString, FStruct>
					NameToItemMap.Add("Sword", Item1);
					NameToItemMap.Add("Shield", Item2);
					NameToItemMap.Add("Potion", Item3);
				}
			}
			)AS");
		UClass* ScriptClass = CompileStructStorageActorClass(Runtime, TEXT("ASCoverageUStructContainers.as"), Source, TEXT("ACoverageStructContainerActor"));
		ASSERT_THAT(IsNotNull(ScriptClass, TEXT("UStruct container actor should compile")));
		if (ScriptClass == nullptr)
		{
			return;
		}

		FActorTestSpawner Spawner;
		Spawner.InitializeGameSubsystems();
		ASSERT_THAT(IsTrue(ScriptClass->IsChildOf(AActor::StaticClass())));
		AActor* Actor = &Spawner.SpawnActorAt<AActor>(FVector::ZeroVector, FRotator::ZeroRotator, FActorSpawnParameters(), ScriptClass);
		ASSERT_THAT(IsNotNull(Actor, TEXT("UStruct container actor should spawn")));
		if (Actor == nullptr)
		{
			return;
		}
		ASSERT_THAT(IsTrue(BeginStructStorageActorPlay(Runtime, *Actor)));

		// Verify TArray<FStruct>
		{
			int32 Length = 0;
			ASSERT_THAT(IsTrue(GetArrayNumByPath(*TestRunner, Actor, TEXT("ItemArray"), Length), TEXT("TArray<FStruct> length should resolve")));
			ASSERT_THAT(AreEqual(3, Length, TEXT("TArray<FStruct> should have 3 elements")));
		}
		VerifyByPath<FIntProperty, int32>(*TestRunner, Actor, TEXT("ItemArray[0].ItemID"), 1, TEXT("TArray<FStruct>[0].ItemID"));
		VerifyByPath<FStrProperty, FString>(*TestRunner, Actor, TEXT("ItemArray[0].ItemName"), FString(TEXT("Sword")), TEXT("TArray<FStruct>[0].ItemName"));
		VerifyByPath<FScriptFloatProperty, FScriptFloatValue>(*TestRunner, Actor, TEXT("ItemArray[0].Weight"), 5.0, TEXT("TArray<FStruct>[0].Weight"));

		VerifyByPath<FIntProperty, int32>(*TestRunner, Actor, TEXT("ItemArray[1].ItemID"), 2, TEXT("TArray<FStruct>[1].ItemID"));
		VerifyByPath<FStrProperty, FString>(*TestRunner, Actor, TEXT("ItemArray[1].ItemName"), FString(TEXT("Shield")), TEXT("TArray<FStruct>[1].ItemName"));

		VerifyByPath<FIntProperty, int32>(*TestRunner, Actor, TEXT("ItemArray[2].ItemID"), 3, TEXT("TArray<FStruct>[2].ItemID"));
		VerifyByPath<FScriptFloatProperty, FScriptFloatValue>(*TestRunner, Actor, TEXT("ItemArray[2].Weight"), 0.5, TEXT("TArray<FStruct>[2].Weight"));

		// Verify TMap<int, FStruct>
		{
			int32 Count = 0;
			ASSERT_THAT(IsTrue(GetMapNumByPath(*TestRunner, Actor, TEXT("IDToItemMap"), Count), TEXT("TMap<int, FStruct> length should resolve")));
			ASSERT_THAT(AreEqual(3, Count, TEXT("TMap<int, FStruct> should have 3 entries")));
		}

		const FStructProperty* ItemMapValueStructProperty = nullptr;
		const void* ShieldValueAddress = nullptr;
		ASSERT_THAT(IsTrue(GetMapStructValueByPath(*TestRunner, Actor, TEXT("IDToItemMap"), 2, ItemMapValueStructProperty, ShieldValueAddress),
			TEXT("TMap<int,FStruct> value should be readable by key")));
		if (ItemMapValueStructProperty == nullptr || ItemMapValueStructProperty->Struct == nullptr || ShieldValueAddress == nullptr)
		{
			return;
		}

		FIntProperty* ItemIDProperty = FindFProperty<FIntProperty>(ItemMapValueStructProperty->Struct, TEXT("ItemID"));
		FStrProperty* ItemNameProperty = FindFProperty<FStrProperty>(ItemMapValueStructProperty->Struct, TEXT("ItemName"));
		FScriptFloatProperty* WeightProperty = FindFProperty<FScriptFloatProperty>(ItemMapValueStructProperty->Struct, TEXT("Weight"));
		ASSERT_THAT(IsNotNull(ItemIDProperty, TEXT("TMap<int,FStruct> value should expose ItemID")));
		ASSERT_THAT(IsNotNull(ItemNameProperty, TEXT("TMap<int,FStruct> value should expose ItemName")));
		ASSERT_THAT(IsNotNull(WeightProperty, TEXT("TMap<int,FStruct> value should expose Weight")));
		if (ItemIDProperty == nullptr || ItemNameProperty == nullptr || WeightProperty == nullptr)
		{
			return;
		}

		ASSERT_THAT(AreEqual(2, ItemIDProperty->GetPropertyValue_InContainer(ShieldValueAddress),
			TEXT("TMap<int,FStruct> should preserve struct int value fields")));
		ASSERT_THAT(AreEqual(FString(TEXT("Shield")), ItemNameProperty->GetPropertyValue_InContainer(ShieldValueAddress),
			TEXT("TMap<int,FStruct> should preserve struct string value fields")));
		ASSERT_THAT(IsNear(10.0, WeightProperty->GetPropertyValue_InContainer(ShieldValueAddress), 0.0001,
			TEXT("TMap<int,FStruct> should preserve struct float value fields")));

		// Verify TMap<FString, FStruct>
		{
			int32 Count = 0;
			ASSERT_THAT(IsTrue(GetMapNumByPath(*TestRunner, Actor, TEXT("NameToItemMap"), Count), TEXT("TMap<FString, FStruct> length should resolve")));
			ASSERT_THAT(AreEqual(3, Count, TEXT("TMap<FString, FStruct> should have 3 entries")));
		}

		const FStructProperty* StringMapValueStructProperty = nullptr;
		const void* PotionValueAddress = nullptr;
		ASSERT_THAT(IsTrue(GetMapStructValueByPath<FStrProperty, FString>(
			*TestRunner,
			Actor,
			TEXT("NameToItemMap"),
			FString(TEXT("Potion")),
			StringMapValueStructProperty,
			PotionValueAddress),
			TEXT("TMap<FString,FStruct> value should be readable by key")));
		if (StringMapValueStructProperty == nullptr || StringMapValueStructProperty->Struct == nullptr || PotionValueAddress == nullptr)
		{
			return;
		}
		ASSERT_THAT(AreEqual(ItemMapValueStructProperty->Struct, StringMapValueStructProperty->Struct,
			TEXT("TMap<int,FStruct> and TMap<FString,FStruct> values should share the same generated UScriptStruct")));
		if (StringMapValueStructProperty->Struct != ItemMapValueStructProperty->Struct)
		{
			return;
		}
		ASSERT_THAT(AreEqual(3, ItemIDProperty->GetPropertyValue_InContainer(PotionValueAddress),
			TEXT("TMap<FString,FStruct> should preserve struct int value fields")));
		ASSERT_THAT(AreEqual(FString(TEXT("Potion")), ItemNameProperty->GetPropertyValue_InContainer(PotionValueAddress),
			TEXT("TMap<FString,FStruct> should preserve struct string value fields")));
		ASSERT_THAT(IsNear(0.5, WeightProperty->GetPropertyValue_InContainer(PotionValueAddress), 0.0001,
			TEXT("TMap<FString,FStruct> should preserve struct float value fields")));
	}

	TEST_METHOD(UStructHashableMapKeyAndSetElement)
	{
		FRuntimeLiteralFixture Runtime(*TestRunner);
		const FString Source = TEXT(R"AS(
			USTRUCT(BlueprintType)
			struct FHashableStructKey
			{
				UPROPERTY()
				int ID = 0;

				UPROPERTY()
				FName Tag;

				bool opEquals(const FHashableStructKey& Other) const
				{
					return ID == Other.ID && Tag == Other.Tag;
				}

				uint32 Hash() const
				{
					return uint32(ID * 31) + Tag.GetHash();
				}
			}

			UCLASS()
			class ACoverageStructHashableContainerActor : AActor
			{
				UPROPERTY()
				TMap<FHashableStructKey, int> StructToIntMap;

				UPROPERTY()
				TSet<FHashableStructKey> StructSet;

				UPROPERTY()
				bool MapContainsOriginal = false;

				UPROPERTY()
				bool MapFindOriginal = false;

				UPROPERTY()
				int MapFoundValue = 0;

				UPROPERTY()
				bool MapOverwriteWorked = false;

				UPROPERTY()
				bool SetContainsOriginal = false;

				UPROPERTY()
				bool SetDedupWorked = false;

				UPROPERTY()
				bool SetRemoveWorked = false;

				FHashableStructKey MakeKey(int ID, FName Tag)
				{
					FHashableStructKey Key;
					Key.ID = ID;
					Key.Tag = Tag;
					return Key;
				}

				UFUNCTION(BlueprintOverride)
				void BeginPlay()
				{
					FHashableStructKey Alpha = MakeKey(1, FName("Alpha"));
					FHashableStructKey AlphaDuplicate = MakeKey(1, FName("Alpha"));
					FHashableStructKey Beta = MakeKey(2, FName("Beta"));

					StructToIntMap.Add(Alpha, 10);
					StructToIntMap.Add(Beta, 20);
					MapContainsOriginal = StructToIntMap.Contains(AlphaDuplicate);
					MapFindOriginal = StructToIntMap.Find(AlphaDuplicate, MapFoundValue);
					StructToIntMap.Add(AlphaDuplicate, 15);
					MapOverwriteWorked = StructToIntMap[Alpha] == 15;

					StructSet.Add(Alpha);
					StructSet.Add(AlphaDuplicate);
					StructSet.Add(Beta);
					SetContainsOriginal = StructSet.Contains(AlphaDuplicate);
					SetDedupWorked = StructSet.Num() == 2;
					SetRemoveWorked = StructSet.Remove(AlphaDuplicate) && !StructSet.Contains(Alpha);
				}
			}
			)AS");
		UClass* ScriptClass = CompileStructStorageActorClass(Runtime, TEXT("ASCoverageUStructHashableMapKeyAndSetElement.as"), Source, TEXT("ACoverageStructHashableContainerActor"));
		ASSERT_THAT(IsNotNull(ScriptClass, TEXT("UStruct hashable container actor should compile")));
		if (ScriptClass == nullptr)
		{
			return;
		}

		FStructProperty* StructToIntMapKey = nullptr;
		if (FMapProperty* StructToIntMapProperty = FindFProperty<FMapProperty>(ScriptClass, TEXT("StructToIntMap")))
		{
			StructToIntMapKey = CastField<FStructProperty>(StructToIntMapProperty->KeyProp);
			ASSERT_THAT(IsNotNull(StructToIntMapKey, TEXT("TMap<FStruct,int> key should reflect as FStructProperty")));
			ASSERT_THAT(IsNotNull(CastField<FIntProperty>(StructToIntMapProperty->ValueProp), TEXT("TMap<FStruct,int> value should reflect as FIntProperty")));
		}
		else
		{
			ASSERT_THAT(IsNotNull(StructToIntMapProperty, TEXT("StructToIntMap should reflect as FMapProperty")));
			return;
		}

		FSetProperty* StructSetProperty = FindFProperty<FSetProperty>(ScriptClass, TEXT("StructSet"));
		ASSERT_THAT(IsNotNull(StructSetProperty, TEXT("StructSet should reflect as FSetProperty")));
		if (StructSetProperty == nullptr)
		{
			return;
		}
		ASSERT_THAT(IsNotNull(CastField<FStructProperty>(StructSetProperty->ElementProp), TEXT("TSet<FStruct> element should reflect as FStructProperty")));
		if (StructToIntMapKey != nullptr)
		{
			UScriptStruct::ICppStructOps* CppStructOps = StructToIntMapKey->Struct != nullptr ? StructToIntMapKey->Struct->GetCppStructOps() : nullptr;
			ASSERT_THAT(IsNotNull(CppStructOps, TEXT("hashable AS struct key should expose cpp struct ops")));
			if (CppStructOps == nullptr)
			{
				return;
			}
			ASSERT_THAT(IsTrue(CppStructOps->HasGetTypeHash(), TEXT("hashable AS struct key should expose GetTypeHash")));
			ASSERT_THAT(IsTrue(EnumHasAnyFlags(CppStructOps->GetComputedPropertyFlags(), CPF_HasGetValueTypeHash),
				TEXT("hashable AS struct key should carry CPF_HasGetValueTypeHash as a computed property flag")));
		}

		FActorTestSpawner Spawner;
		Spawner.InitializeGameSubsystems();
		ASSERT_THAT(IsTrue(ScriptClass->IsChildOf(AActor::StaticClass())));
		AActor* Actor = &Spawner.SpawnActorAt<AActor>(FVector::ZeroVector, FRotator::ZeroRotator, FActorSpawnParameters(), ScriptClass);
		ASSERT_THAT(IsNotNull(Actor, TEXT("UStruct hashable container actor should spawn")));
		if (Actor == nullptr)
		{
			return;
		}
		ASSERT_THAT(IsTrue(BeginStructStorageActorPlay(Runtime, *Actor)));

		int32 MapCount = 0;
		ASSERT_THAT(IsTrue(GetMapNumByPath(*TestRunner, Actor, TEXT("StructToIntMap"), MapCount), TEXT("TMap<FStruct,int> count should resolve")));
		ASSERT_THAT(AreEqual(2, MapCount, TEXT("TMap<FStruct,int> should deduplicate equal struct keys")));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("MapContainsOriginal"), true, TEXT("TMap<FStruct,int>.Contains should use opEquals and Hash"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("MapFindOriginal"), true, TEXT("TMap<FStruct,int>.Find should use opEquals and Hash"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FIntProperty, int32>(*TestRunner, Actor, TEXT("MapFoundValue"), 10, TEXT("TMap<FStruct,int>.Find should copy the original value"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("MapOverwriteWorked"), true, TEXT("TMap<FStruct,int>.Add should overwrite equal struct keys"))));

		int32 SetCount = 0;
		ASSERT_THAT(IsTrue(GetSetNumByPath(*TestRunner, Actor, TEXT("StructSet"), SetCount), TEXT("TSet<FStruct> count should resolve")));
		ASSERT_THAT(AreEqual(1, SetCount, TEXT("TSet<FStruct> should contain only Beta after removing Alpha")));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("SetContainsOriginal"), true, TEXT("TSet<FStruct>.Contains should use opEquals and Hash"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("SetDedupWorked"), true, TEXT("TSet<FStruct> should deduplicate equal struct elements"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("SetRemoveWorked"), true, TEXT("TSet<FStruct>.Remove should remove matching struct element"))));
	}

	TEST_METHOD(UStructNestedContainerCopySemantics)
	{
		FRuntimeLiteralFixture Runtime(*TestRunner);
		const FString Source = TEXT(R"AS(
			USTRUCT()
			struct FNestedContainerCopyStruct
			{
				UPROPERTY()
				TArray<int> Values;

				UPROPERTY()
				TMap<int, int> Scores;

				UPROPERTY()
				TSet<int> Tags;
			}

			UCLASS()
			class ANestedContainerCopyActor : AActor
			{
				UPROPERTY()
				bool bArrayIndependent = false;

				UPROPERTY()
				bool bMapIndependent = false;

				UPROPERTY()
				bool bSetIndependent = false;

				UFUNCTION(BlueprintOverride)
				void BeginPlay()
				{
					FNestedContainerCopyStruct Original;
					Original.Values.Add(1);
					Original.Scores.Add(1, 10);
					Original.Tags.Add(1);

					FNestedContainerCopyStruct Copy = Original;
					Copy.Values.Add(2);
					Copy.Scores.Add(2, 20);
					Copy.Tags.Add(2);

					bArrayIndependent = Original.Values.Num() == 1 && Copy.Values.Num() == 2;
					bMapIndependent = Original.Scores.Num() == 1 && Copy.Scores.Num() == 2;
					bSetIndependent = Original.Tags.Num() == 1 && Copy.Tags.Num() == 2;
				}
			}
			)AS");
		UClass* ScriptClass = CompileStructStorageActorClass(Runtime, TEXT("ASCoverageUStructNestedContainerCopy.as"), Source, TEXT("ANestedContainerCopyActor"));
		ASSERT_THAT(IsNotNull(ScriptClass, TEXT("nested USTRUCT container copy fixture should compile")));
		if (ScriptClass == nullptr)
		{
			return;
		}

		FActorTestSpawner Spawner;
		Spawner.InitializeGameSubsystems();
		ASSERT_THAT(IsTrue(ScriptClass->IsChildOf(AActor::StaticClass())));
		AActor* Actor = &Spawner.SpawnActorAt<AActor>(FVector::ZeroVector, FRotator::ZeroRotator, FActorSpawnParameters(), ScriptClass);
		ASSERT_THAT(IsNotNull(Actor, TEXT("nested USTRUCT container copy actor should spawn")));
		if (Actor == nullptr)
		{
			return;
		}
		ASSERT_THAT(IsTrue(BeginStructStorageActorPlay(Runtime, *Actor)));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("bArrayIndependent"), true,
			TEXT("copied USTRUCT TArray should not alias the source"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("bMapIndependent"), true,
			TEXT("copied USTRUCT TMap should not alias the source"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("bSetIndependent"), true,
			TEXT("copied USTRUCT TSet should not alias the source"))));
	}
};

#endif
