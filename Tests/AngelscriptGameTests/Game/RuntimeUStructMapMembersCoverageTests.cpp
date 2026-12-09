#include "BindTestHarness.h"
#include "Game/HeadlessGameWorld.h"
#include "Bindings/RuntimePreprocessorTestUtils.h"
#include "Bindings/RuntimeStructMemberTestAccess.h"
#include "Bindings/RuntimeTestPropertyPaths.h"
#include "GameFramework/Actor.h"

#if WITH_ANGELSCRIPT_TESTS

using namespace AngelscriptPreprocessorTestUtils;
using namespace AngelscriptStructMemberAccess;
using namespace AngelscriptTestPropertyPaths;

struct FBindFixture_RuntimeUStructMapMembersCoverageTests_UStructMapMembersCoverage_0 : ::AngelscriptBindTest::FBindTestFixtureBase
{
	using UStructMapMembersCoverage = FBindFixture_RuntimeUStructMapMembersCoverageTests_UStructMapMembersCoverage_0;

	static UClass* CompileStructMapMembersActorClass(FRuntimeLiteralFixture& Runtime, const TCHAR* File, const FString& Source, const TCHAR* Name)
	{
		FCompileObservation Observation;
		const FName ModuleName(*FPaths::GetBaseFilename(File));
		return Runtime.Compile(ModuleName, File, Source, Observation) ? Runtime.CompiledOwner->FindScriptClass(Name) : nullptr;
	}

	static bool BeginStructMapMembersActorPlay(FRuntimeLiteralFixture& Runtime, AActor& Actor)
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

	void UStructExtendedMapMemberPermutationMatrix()
	{
		FRuntimeLiteralFixture Runtime(*TestRunner);
		const FString Source = TEXT(R"AS(
			UCLASS()
			class UCoverageStructExtendedMemberMapObject : UObject
			{
				UPROPERTY()
				int Value = 0;
			}

			USTRUCT(BlueprintType)
			struct FStructMemberExtendedKey
			{
				UPROPERTY()
				int ID = 0;

				UPROPERTY()
				FName Tag;

				bool opEquals(const FStructMemberExtendedKey& Other) const
				{
					return ID == Other.ID && Tag == Other.Tag;
				}

				uint32 Hash() const
				{
					return uint32(ID * 811) + Tag.GetHash();
				}
			}

			USTRUCT(BlueprintType)
			struct FStructMemberExtendedValue
			{
				UPROPERTY()
				int Score = 0;

				UPROPERTY()
				FString Label;
			}

			USTRUCT(BlueprintType)
			struct FStructExtendedMapOwner
			{
				UPROPERTY()
				TMap<FName, FStructMemberExtendedValue> NameToValue;

				UPROPERTY()
				TMap<FString, FStructMemberExtendedValue> StringToValue;

				UPROPERTY()
				TMap<bool, FStructMemberExtendedValue> BoolToValue;

				UPROPERTY()
				TMap<float, FStructMemberExtendedValue> FloatToValue;

				UPROPERTY()
				TMap<UCoverageStructExtendedMemberMapObject, FStructMemberExtendedValue> ObjectToValue;

				UPROPERTY()
				TMap<FStructMemberExtendedKey, FString> KeyToString;

				UPROPERTY()
				TMap<FStructMemberExtendedKey, FName> KeyToName;

				UPROPERTY()
				TMap<FStructMemberExtendedKey, bool> KeyToBool;

				UPROPERTY()
				TMap<FStructMemberExtendedKey, float> KeyToFloat;

				UPROPERTY()
				TMap<FStructMemberExtendedKey, UCoverageStructExtendedMemberMapObject> KeyToObject;
			}

			UCLASS()
			class ACoverageStructExtendedMapMemberActor : AActor
			{
				UPROPERTY()
				FStructExtendedMapOwner Data;

				UPROPERTY()
				bool NameToValueFindWorked = false;

				UPROPERTY()
				int NameToValueFoundScore = 0;

				UPROPERTY()
				bool StringToValueFindWorked = false;

				UPROPERTY()
				int StringToValueFoundScore = 0;

				UPROPERTY()
				bool BoolToValueFindWorked = false;

				UPROPERTY()
				int BoolToValueFoundScore = 0;

				UPROPERTY()
				bool FloatToValueFindWorked = false;

				UPROPERTY()
				int FloatToValueFoundScore = 0;

				UPROPERTY()
				bool ObjectToValueFindWorked = false;

				UPROPERTY()
				int ObjectToValueFoundScore = 0;

				UPROPERTY()
				bool KeyToStringFindWorked = false;

				UPROPERTY()
				FString KeyToStringFound;

				UPROPERTY()
				bool KeyToNameFindWorked = false;

				UPROPERTY()
				FName KeyToNameFound;

				UPROPERTY()
				bool KeyToBoolFindWorked = false;

				UPROPERTY()
				bool KeyToBoolFound = false;

				UPROPERTY()
				bool KeyToFloatFindWorked = false;

				UPROPERTY()
				float KeyToFloatFound = 0.0f;

				UPROPERTY()
				bool KeyToObjectFindWorked = false;

				UPROPERTY()
				int KeyToObjectFoundValue = 0;

				FStructMemberExtendedKey MakeKey(int ID, FName Tag)
				{
					FStructMemberExtendedKey Key;
					Key.ID = ID;
					Key.Tag = Tag;
					return Key;
				}

				FStructMemberExtendedValue MakeValue(int Score, FString Label)
				{
					FStructMemberExtendedValue Value;
					Value.Score = Score;
					Value.Label = Label;
					return Value;
				}

				UCoverageStructExtendedMemberMapObject MakeObject(int Value)
				{
					UCoverageStructExtendedMemberMapObject Object = Cast<UCoverageStructExtendedMemberMapObject>(NewObject(this, UCoverageStructExtendedMemberMapObject::StaticClass()));
					Object.Value = Value;
					return Object;
				}

				UFUNCTION(BlueprintOverride)
				void BeginPlay()
				{
					Data.NameToValue.Add(FName("NameA"), MakeValue(101, "NameA"));
					Data.NameToValue.Add(FName("NameB"), MakeValue(102, "NameB"));
					FStructMemberExtendedValue FoundValue;
					NameToValueFindWorked = Data.NameToValue.Find(FName("NameB"), FoundValue);
					NameToValueFoundScore = FoundValue.Score;

					Data.StringToValue.Add("StringA", MakeValue(201, "StringA"));
					Data.StringToValue.Add("StringB", MakeValue(202, "StringB"));
					StringToValueFindWorked = Data.StringToValue.Find("StringB", FoundValue);
					StringToValueFoundScore = FoundValue.Score;

					Data.BoolToValue.Add(true, MakeValue(301, "BoolTrue"));
					Data.BoolToValue.Add(false, MakeValue(302, "BoolFalse"));
					BoolToValueFindWorked = Data.BoolToValue.Find(false, FoundValue);
					BoolToValueFoundScore = FoundValue.Score;

					Data.FloatToValue.Add(401.5f, MakeValue(401, "FloatA"));
					Data.FloatToValue.Add(402.5f, MakeValue(402, "FloatB"));
					FloatToValueFindWorked = Data.FloatToValue.Find(402.5f, FoundValue);
					FloatToValueFoundScore = FoundValue.Score;

					UCoverageStructExtendedMemberMapObject ObjectA = MakeObject(410);
					UCoverageStructExtendedMemberMapObject ObjectB = MakeObject(420);
					Data.ObjectToValue.Add(ObjectA, MakeValue(411, "ObjectA"));
					Data.ObjectToValue.Add(ObjectB, MakeValue(422, "ObjectB"));
					ObjectToValueFindWorked = Data.ObjectToValue.Find(ObjectB, FoundValue);
					ObjectToValueFoundScore = FoundValue.Score;

					FStructMemberExtendedKey Alpha = MakeKey(401, FName("Alpha"));
					FStructMemberExtendedKey AlphaDuplicate = MakeKey(401, FName("Alpha"));
					FStructMemberExtendedKey Beta = MakeKey(402, FName("Beta"));

					Data.KeyToString.Add(Alpha, "StringValue");
					Data.KeyToString.Add(Beta, "StringOther");
					KeyToStringFindWorked = Data.KeyToString.Find(AlphaDuplicate, KeyToStringFound);

					Data.KeyToName.Add(Alpha, FName("NameValue"));
					Data.KeyToName.Add(Beta, FName("NameOther"));
					KeyToNameFindWorked = Data.KeyToName.Find(AlphaDuplicate, KeyToNameFound);

					Data.KeyToBool.Add(Alpha, true);
					Data.KeyToBool.Add(Beta, false);
					KeyToBoolFindWorked = Data.KeyToBool.Find(AlphaDuplicate, KeyToBoolFound);

					Data.KeyToFloat.Add(Alpha, 72.5f);
					Data.KeyToFloat.Add(Beta, 73.5f);
					KeyToFloatFindWorked = Data.KeyToFloat.Find(AlphaDuplicate, KeyToFloatFound);

					Data.KeyToObject.Add(Alpha, MakeObject(801));
					Data.KeyToObject.Add(Beta, MakeObject(802));
					UCoverageStructExtendedMemberMapObject FoundObject = nullptr;
					KeyToObjectFindWorked = Data.KeyToObject.Find(Beta, FoundObject);
					KeyToObjectFoundValue = FoundObject != nullptr ? FoundObject.Value : -1;
				}
			}
			)AS");
		UClass* ScriptClass = CompileStructMapMembersActorClass(Runtime, TEXT("ASCoverageUStructExtendedMapMemberPermutationMatrix.as"), Source, TEXT("ACoverageStructExtendedMapMemberActor"));
		ASSERT_THAT(IsNotNull(ScriptClass, TEXT("UStruct extended map-member actor should compile")));
		if (ScriptClass == nullptr)
		{
			return;
		}

		FStructProperty* DataProperty = FindFProperty<FStructProperty>(ScriptClass, TEXT("Data"));
		ASSERT_THAT(IsNotNull(DataProperty, TEXT("Extended map owner USTRUCT property should reflect")));
		if (DataProperty == nullptr || DataProperty->Struct == nullptr)
		{
			return;
		}

		FMapProperty* NameToValueProperty = FindFProperty<FMapProperty>(DataProperty->Struct, TEXT("NameToValue"));
		FMapProperty* StringToValueProperty = FindFProperty<FMapProperty>(DataProperty->Struct, TEXT("StringToValue"));
		FMapProperty* BoolToValueProperty = FindFProperty<FMapProperty>(DataProperty->Struct, TEXT("BoolToValue"));
		FMapProperty* FloatToValueProperty = FindFProperty<FMapProperty>(DataProperty->Struct, TEXT("FloatToValue"));
		FMapProperty* ObjectToValueProperty = FindFProperty<FMapProperty>(DataProperty->Struct, TEXT("ObjectToValue"));
		FMapProperty* KeyToStringProperty = FindFProperty<FMapProperty>(DataProperty->Struct, TEXT("KeyToString"));
		FMapProperty* KeyToNameProperty = FindFProperty<FMapProperty>(DataProperty->Struct, TEXT("KeyToName"));
		FMapProperty* KeyToBoolProperty = FindFProperty<FMapProperty>(DataProperty->Struct, TEXT("KeyToBool"));
		FMapProperty* KeyToFloatProperty = FindFProperty<FMapProperty>(DataProperty->Struct, TEXT("KeyToFloat"));
		FMapProperty* KeyToObjectProperty = FindFProperty<FMapProperty>(DataProperty->Struct, TEXT("KeyToObject"));
		ASSERT_THAT(IsNotNull(NameToValueProperty, TEXT("USTRUCT member TMap<FName,FStruct> should reflect")));
		ASSERT_THAT(IsNotNull(StringToValueProperty, TEXT("USTRUCT member TMap<FString,FStruct> should reflect")));
		ASSERT_THAT(IsNotNull(BoolToValueProperty, TEXT("USTRUCT member TMap<bool,FStruct> should reflect")));
		ASSERT_THAT(IsNotNull(FloatToValueProperty, TEXT("USTRUCT member TMap<float,FStruct> should reflect")));
		ASSERT_THAT(IsNotNull(ObjectToValueProperty, TEXT("USTRUCT member TMap<UObject,FStruct> should reflect")));
		ASSERT_THAT(IsNotNull(KeyToStringProperty, TEXT("USTRUCT member TMap<FStruct,FString> should reflect")));
		ASSERT_THAT(IsNotNull(KeyToNameProperty, TEXT("USTRUCT member TMap<FStruct,FName> should reflect")));
		ASSERT_THAT(IsNotNull(KeyToBoolProperty, TEXT("USTRUCT member TMap<FStruct,bool> should reflect")));
		ASSERT_THAT(IsNotNull(KeyToFloatProperty, TEXT("USTRUCT member TMap<FStruct,float> should reflect")));
		ASSERT_THAT(IsNotNull(KeyToObjectProperty, TEXT("USTRUCT member TMap<FStruct,UObject> should reflect")));
		if (NameToValueProperty == nullptr || StringToValueProperty == nullptr || BoolToValueProperty == nullptr
			|| FloatToValueProperty == nullptr || ObjectToValueProperty == nullptr || KeyToStringProperty == nullptr
			|| KeyToNameProperty == nullptr || KeyToBoolProperty == nullptr || KeyToFloatProperty == nullptr
			|| KeyToObjectProperty == nullptr)
		{
			return;
		}

		FStructProperty* NameValueProperty = CastField<FStructProperty>(NameToValueProperty->ValueProp);
		FStructProperty* StringValueProperty = CastField<FStructProperty>(StringToValueProperty->ValueProp);
		FStructProperty* BoolValueProperty = CastField<FStructProperty>(BoolToValueProperty->ValueProp);
		FStructProperty* FloatValueProperty = CastField<FStructProperty>(FloatToValueProperty->ValueProp);
		FStructProperty* ObjectValueProperty = CastField<FStructProperty>(ObjectToValueProperty->ValueProp);
		FStructProperty* StringKeyProperty = CastField<FStructProperty>(KeyToStringProperty->KeyProp);
		FStructProperty* NameKeyProperty = CastField<FStructProperty>(KeyToNameProperty->KeyProp);
		FStructProperty* BoolKeyProperty = CastField<FStructProperty>(KeyToBoolProperty->KeyProp);
		FStructProperty* FloatKeyProperty = CastField<FStructProperty>(KeyToFloatProperty->KeyProp);
		FStructProperty* ObjectKeyProperty = CastField<FStructProperty>(KeyToObjectProperty->KeyProp);
		ASSERT_THAT(IsNotNull(CastField<FNameProperty>(NameToValueProperty->KeyProp),
			TEXT("USTRUCT member TMap<FName,FStruct> key should be FNameProperty")));
		ASSERT_THAT(IsNotNull(CastField<FStrProperty>(StringToValueProperty->KeyProp),
			TEXT("USTRUCT member TMap<FString,FStruct> key should be FStrProperty")));
		ASSERT_THAT(IsNotNull(CastField<FBoolProperty>(BoolToValueProperty->KeyProp),
			TEXT("USTRUCT member TMap<bool,FStruct> key should be FBoolProperty")));
		ASSERT_THAT(IsNotNull(CastField<FScriptFloatProperty>(FloatToValueProperty->KeyProp),
			TEXT("USTRUCT member TMap<float,FStruct> key should use script float storage")));
		ASSERT_THAT(IsNotNull(CastField<FObjectProperty>(ObjectToValueProperty->KeyProp),
			TEXT("USTRUCT member TMap<UObject,FStruct> key should be FObjectProperty")));
		ASSERT_THAT(IsNotNull(NameValueProperty, TEXT("USTRUCT member TMap<FName,FStruct> value should be FStructProperty")));
		ASSERT_THAT(IsNotNull(StringValueProperty, TEXT("USTRUCT member TMap<FString,FStruct> value should be FStructProperty")));
		ASSERT_THAT(IsNotNull(BoolValueProperty, TEXT("USTRUCT member TMap<bool,FStruct> value should be FStructProperty")));
		ASSERT_THAT(IsNotNull(FloatValueProperty, TEXT("USTRUCT member TMap<float,FStruct> value should be FStructProperty")));
		ASSERT_THAT(IsNotNull(ObjectValueProperty, TEXT("USTRUCT member TMap<UObject,FStruct> value should be FStructProperty")));
		ASSERT_THAT(IsNotNull(StringKeyProperty, TEXT("USTRUCT member TMap<FStruct,FString> key should be FStructProperty")));
		ASSERT_THAT(IsNotNull(NameKeyProperty, TEXT("USTRUCT member TMap<FStruct,FName> key should be FStructProperty")));
		ASSERT_THAT(IsNotNull(BoolKeyProperty, TEXT("USTRUCT member TMap<FStruct,bool> key should be FStructProperty")));
		ASSERT_THAT(IsNotNull(FloatKeyProperty, TEXT("USTRUCT member TMap<FStruct,float> key should be FStructProperty")));
		ASSERT_THAT(IsNotNull(ObjectKeyProperty, TEXT("USTRUCT member TMap<FStruct,UObject> key should be FStructProperty")));
		ASSERT_THAT(IsNotNull(CastField<FStrProperty>(KeyToStringProperty->ValueProp),
			TEXT("USTRUCT member TMap<FStruct,FString> value should be FStrProperty")));
		ASSERT_THAT(IsNotNull(CastField<FNameProperty>(KeyToNameProperty->ValueProp),
			TEXT("USTRUCT member TMap<FStruct,FName> value should be FNameProperty")));
		ASSERT_THAT(IsNotNull(CastField<FBoolProperty>(KeyToBoolProperty->ValueProp),
			TEXT("USTRUCT member TMap<FStruct,bool> value should be FBoolProperty")));
		ASSERT_THAT(IsNotNull(CastField<FScriptFloatProperty>(KeyToFloatProperty->ValueProp),
			TEXT("USTRUCT member TMap<FStruct,float> value should use script float storage")));
		ASSERT_THAT(IsNotNull(CastField<FObjectProperty>(KeyToObjectProperty->ValueProp),
			TEXT("USTRUCT member TMap<FStruct,UObject> value should be FObjectProperty")));
		if (NameValueProperty == nullptr || NameValueProperty->Struct == nullptr
			|| StringValueProperty == nullptr || StringValueProperty->Struct == nullptr
			|| BoolValueProperty == nullptr || BoolValueProperty->Struct == nullptr
			|| FloatValueProperty == nullptr || FloatValueProperty->Struct == nullptr
			|| ObjectValueProperty == nullptr || ObjectValueProperty->Struct == nullptr
			|| StringKeyProperty == nullptr || StringKeyProperty->Struct == nullptr
			|| NameKeyProperty == nullptr || NameKeyProperty->Struct == nullptr
			|| BoolKeyProperty == nullptr || BoolKeyProperty->Struct == nullptr
			|| FloatKeyProperty == nullptr || FloatKeyProperty->Struct == nullptr
			|| ObjectKeyProperty == nullptr || ObjectKeyProperty->Struct == nullptr)
		{
			return;
		}

		ASSERT_THAT(AreEqual(NameValueProperty->Struct, StringValueProperty->Struct,
			TEXT("USTRUCT member simple-key maps should reuse the value UScriptStruct")));
		ASSERT_THAT(AreEqual(NameValueProperty->Struct, BoolValueProperty->Struct,
			TEXT("USTRUCT member bool-key map should reuse the value UScriptStruct")));
		ASSERT_THAT(AreEqual(NameValueProperty->Struct, FloatValueProperty->Struct,
			TEXT("USTRUCT member float-key map should reuse the value UScriptStruct")));
		ASSERT_THAT(AreEqual(NameValueProperty->Struct, ObjectValueProperty->Struct,
			TEXT("USTRUCT member object-key map should reuse the value UScriptStruct")));
		ASSERT_THAT(AreEqual(StringKeyProperty->Struct, NameKeyProperty->Struct,
			TEXT("USTRUCT member string/name value maps should reuse the key UScriptStruct")));
		ASSERT_THAT(AreEqual(StringKeyProperty->Struct, BoolKeyProperty->Struct,
			TEXT("USTRUCT member bool value map should reuse the key UScriptStruct")));
		ASSERT_THAT(AreEqual(StringKeyProperty->Struct, FloatKeyProperty->Struct,
			TEXT("USTRUCT member float value map should reuse the key UScriptStruct")));
		ASSERT_THAT(AreEqual(StringKeyProperty->Struct, ObjectKeyProperty->Struct,
			TEXT("USTRUCT member object value map should reuse the key UScriptStruct")));

		FActorTestSpawner Spawner;
		Spawner.InitializeGameSubsystems();
		ASSERT_THAT(IsTrue(ScriptClass->IsChildOf(AActor::StaticClass())));
		AActor* Actor = &Spawner.SpawnActorAt<AActor>(FVector::ZeroVector, FRotator::ZeroRotator, FActorSpawnParameters(), ScriptClass);
		ASSERT_THAT(IsNotNull(Actor, TEXT("UStruct extended map-member actor should spawn")));
		if (Actor == nullptr)
		{
			return;
		}
		ASSERT_THAT(IsTrue(BeginStructMapMembersActorPlay(Runtime, *Actor)));

		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("NameToValueFindWorked"), true,
			TEXT("USTRUCT member TMap<FName,FStruct> should support Find"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FIntProperty, int32>(*TestRunner, Actor, TEXT("NameToValueFoundScore"), 102,
			TEXT("USTRUCT member TMap<FName,FStruct> should preserve struct values"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("StringToValueFindWorked"), true,
			TEXT("USTRUCT member TMap<FString,FStruct> should support Find"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FIntProperty, int32>(*TestRunner, Actor, TEXT("StringToValueFoundScore"), 202,
			TEXT("USTRUCT member TMap<FString,FStruct> should preserve struct values"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("BoolToValueFindWorked"), true,
			TEXT("USTRUCT member TMap<bool,FStruct> should support Find"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FIntProperty, int32>(*TestRunner, Actor, TEXT("BoolToValueFoundScore"), 302,
			TEXT("USTRUCT member TMap<bool,FStruct> should preserve struct values"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("FloatToValueFindWorked"), true,
			TEXT("USTRUCT member TMap<float,FStruct> should support Find"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FIntProperty, int32>(*TestRunner, Actor, TEXT("FloatToValueFoundScore"), 402,
			TEXT("USTRUCT member TMap<float,FStruct> should preserve struct values"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("ObjectToValueFindWorked"), true,
			TEXT("USTRUCT member TMap<UObject,FStruct> should support Find"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FIntProperty, int32>(*TestRunner, Actor, TEXT("ObjectToValueFoundScore"), 422,
			TEXT("USTRUCT member TMap<UObject,FStruct> should preserve struct values"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("KeyToStringFindWorked"), true,
			TEXT("USTRUCT member TMap<FStruct,FString> should support equivalent struct-key Find"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FStrProperty, FString>(*TestRunner, Actor, TEXT("KeyToStringFound"), FString(TEXT("StringValue")),
			TEXT("USTRUCT member TMap<FStruct,FString> should preserve string values"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("KeyToNameFindWorked"), true,
			TEXT("USTRUCT member TMap<FStruct,FName> should support equivalent struct-key Find"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FNameProperty, FName>(*TestRunner, Actor, TEXT("KeyToNameFound"), FName(TEXT("NameValue")),
			TEXT("USTRUCT member TMap<FStruct,FName> should preserve name values"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("KeyToBoolFindWorked"), true,
			TEXT("USTRUCT member TMap<FStruct,bool> should support equivalent struct-key Find"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("KeyToBoolFound"), true,
			TEXT("USTRUCT member TMap<FStruct,bool> should preserve bool values"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("KeyToFloatFindWorked"), true,
			TEXT("USTRUCT member TMap<FStruct,float> should support equivalent struct-key Find"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FScriptFloatProperty, FScriptFloatValue>(*TestRunner, Actor, TEXT("KeyToFloatFound"), 72.5,
			TEXT("USTRUCT member TMap<FStruct,float> should preserve float values"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("KeyToObjectFindWorked"), true,
			TEXT("USTRUCT member TMap<FStruct,UObject> should support equivalent struct-key Find"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FIntProperty, int32>(*TestRunner, Actor, TEXT("KeyToObjectFoundValue"), 802,
			TEXT("USTRUCT member TMap<FStruct,UObject> should preserve object references"))));

		int32 Count = 0;
		ASSERT_THAT(IsTrue(GetMapNumByPath(*TestRunner, Actor, TEXT("Data.NameToValue"), Count),
			TEXT("USTRUCT member TMap<FName,FStruct> count should be readable")));
		ASSERT_THAT(AreEqual(2, Count, TEXT("USTRUCT member TMap<FName,FStruct> should contain two entries")));
		ASSERT_THAT(IsTrue(GetMapNumByPath(*TestRunner, Actor, TEXT("Data.StringToValue"), Count),
			TEXT("USTRUCT member TMap<FString,FStruct> count should be readable")));
		ASSERT_THAT(AreEqual(2, Count, TEXT("USTRUCT member TMap<FString,FStruct> should contain two entries")));
		ASSERT_THAT(IsTrue(GetMapNumByPath(*TestRunner, Actor, TEXT("Data.BoolToValue"), Count),
			TEXT("USTRUCT member TMap<bool,FStruct> count should be readable")));
		ASSERT_THAT(AreEqual(2, Count, TEXT("USTRUCT member TMap<bool,FStruct> should contain true/false entries")));
		ASSERT_THAT(IsTrue(GetMapNumByPath(*TestRunner, Actor, TEXT("Data.FloatToValue"), Count),
			TEXT("USTRUCT member TMap<float,FStruct> count should be readable")));
		ASSERT_THAT(AreEqual(2, Count, TEXT("USTRUCT member TMap<float,FStruct> should contain two entries")));
		ASSERT_THAT(IsTrue(GetMapNumByPath(*TestRunner, Actor, TEXT("Data.ObjectToValue"), Count),
			TEXT("USTRUCT member TMap<UObject,FStruct> count should be readable")));
		ASSERT_THAT(AreEqual(2, Count, TEXT("USTRUCT member TMap<UObject,FStruct> should contain two entries")));
		ASSERT_THAT(IsTrue(GetMapNumByPath(*TestRunner, Actor, TEXT("Data.KeyToFloat"), Count),
			TEXT("USTRUCT member TMap<FStruct,float> count should be readable")));
		ASSERT_THAT(AreEqual(2, Count, TEXT("USTRUCT member TMap<FStruct,float> should contain two entries")));
	}

	void UStructMapKeyValueShapeMatrix()
	{
		FRuntimeLiteralFixture Runtime(*TestRunner);
		const FString Source = TEXT(R"AS(
			UCLASS()
			class UCoverageStructMapValueObject : UObject
			{
				UPROPERTY()
				int Value = 0;
			}

			USTRUCT(BlueprintType)
			struct FStructMapKey
			{
				UPROPERTY()
				int ID = 0;

				UPROPERTY()
				FName Tag;

				bool opEquals(const FStructMapKey& Other) const
				{
					return ID == Other.ID && Tag == Other.Tag;
				}

				uint32 Hash() const
				{
					return uint32(ID * 101) + Tag.GetHash();
				}
			}

			USTRUCT(BlueprintType)
			struct FStructMapValue
			{
				UPROPERTY()
				int Score = 0;

				UPROPERTY()
				FString Label;
			}

			UCLASS()
			class ACoverageStructMapShapeActor : AActor
			{
				UPROPERTY()
				TMap<FName, FStructMapValue> NameToStruct;

				UPROPERTY()
				TMap<FStructMapKey, FStructMapValue> StructToStruct;

				UPROPERTY()
				TMap<FStructMapKey, FString> StructToString;

				UPROPERTY()
				TMap<FStructMapKey, FName> StructToName;

				UPROPERTY()
				TMap<FStructMapKey, UCoverageStructMapValueObject> StructToObject;

				UPROPERTY()
				bool NameFindWorked = false;

				UPROPERTY()
				int NameFoundScore = 0;

				UPROPERTY()
				bool StructStructContains = false;

				UPROPERTY()
				bool StructStructFindWorked = false;

				UPROPERTY()
				int StructStructFoundScore = 0;

				UPROPERTY()
				bool StructStructOverwriteWorked = false;

				UPROPERTY()
				bool StructStringFindWorked = false;

				UPROPERTY()
				FString StructStringFound;

				UPROPERTY()
				bool StructNameFindWorked = false;

				UPROPERTY()
				FName StructNameFound;

				UPROPERTY()
				bool StructObjectFindWorked = false;

				UPROPERTY()
				int StructObjectFoundValue = 0;

				UPROPERTY()
				bool StructRemoveWorked = false;

				FStructMapKey MakeKey(int ID, FName Tag)
				{
					FStructMapKey Key;
					Key.ID = ID;
					Key.Tag = Tag;
					return Key;
				}

				FStructMapValue MakeValue(int Score, FString Label)
				{
					FStructMapValue Value;
					Value.Score = Score;
					Value.Label = Label;
					return Value;
				}

				UFUNCTION(BlueprintOverride)
				void BeginPlay()
				{
					FStructMapKey Alpha = MakeKey(1, FName("Alpha"));
					FStructMapKey AlphaDuplicate = MakeKey(1, FName("Alpha"));
					FStructMapKey Beta = MakeKey(2, FName("Beta"));

					NameToStruct.Add(FName("Primary"), MakeValue(11, "NamePrimary"));
					FStructMapValue NameValue;
					NameFindWorked = NameToStruct.Find(FName("Primary"), NameValue);
					NameFoundScore = NameValue.Score;

					StructToStruct.Add(Alpha, MakeValue(21, "AlphaValue"));
					StructToStruct.Add(Beta, MakeValue(22, "BetaValue"));
					StructStructContains = StructToStruct.Contains(AlphaDuplicate);

					FStructMapValue StructValue;
					StructStructFindWorked = StructToStruct.Find(AlphaDuplicate, StructValue);
					StructStructFoundScore = StructValue.Score;
					StructToStruct.Add(AlphaDuplicate, MakeValue(31, "AlphaOverwrite"));
					StructStructOverwriteWorked = StructToStruct[Alpha].Score == 31;

					StructToString.Add(Alpha, "StringValue");
					StructStringFindWorked = StructToString.Find(AlphaDuplicate, StructStringFound);

					StructToName.Add(Alpha, FName("NameValue"));
					StructNameFindWorked = StructToName.Find(AlphaDuplicate, StructNameFound);

					UCoverageStructMapValueObject Obj = Cast<UCoverageStructMapValueObject>(NewObject(this, UCoverageStructMapValueObject::StaticClass()));
					Obj.Value = 77;
					StructToObject.Add(Alpha, Obj);
					UCoverageStructMapValueObject FoundObj = nullptr;
					StructObjectFindWorked = StructToObject.Find(AlphaDuplicate, FoundObj);
					StructObjectFoundValue = FoundObj != nullptr ? FoundObj.Value : -1;

					StructRemoveWorked = StructToStruct.Remove(Beta) && !StructToStruct.Contains(Beta);
				}
			}
			)AS");
		UClass* ScriptClass = CompileStructMapMembersActorClass(Runtime, TEXT("ASCoverageUStructMapKeyValueShapeMatrix.as"), Source, TEXT("ACoverageStructMapShapeActor"));
		ASSERT_THAT(IsNotNull(ScriptClass, TEXT("UStruct map key/value shape actor should compile")));
		if (ScriptClass == nullptr)
		{
			return;
		}

		FMapProperty* NameToStructProperty = FindFProperty<FMapProperty>(ScriptClass, TEXT("NameToStruct"));
		FMapProperty* StructToStructProperty = FindFProperty<FMapProperty>(ScriptClass, TEXT("StructToStruct"));
		FMapProperty* StructToStringProperty = FindFProperty<FMapProperty>(ScriptClass, TEXT("StructToString"));
		FMapProperty* StructToNameProperty = FindFProperty<FMapProperty>(ScriptClass, TEXT("StructToName"));
		FMapProperty* StructToObjectProperty = FindFProperty<FMapProperty>(ScriptClass, TEXT("StructToObject"));
		ASSERT_THAT(IsNotNull(NameToStructProperty, TEXT("TMap<FName,FStruct> should reflect")));
		ASSERT_THAT(IsNotNull(StructToStructProperty, TEXT("TMap<FStruct,FStruct> should reflect")));
		ASSERT_THAT(IsNotNull(StructToStringProperty, TEXT("TMap<FStruct,FString> should reflect")));
		ASSERT_THAT(IsNotNull(StructToNameProperty, TEXT("TMap<FStruct,FName> should reflect")));
		ASSERT_THAT(IsNotNull(StructToObjectProperty, TEXT("TMap<FStruct,UObject> should reflect")));
		if (NameToStructProperty == nullptr || StructToStructProperty == nullptr || StructToStringProperty == nullptr
			|| StructToNameProperty == nullptr || StructToObjectProperty == nullptr)
		{
			return;
		}

		ASSERT_THAT(IsNotNull(CastField<FNameProperty>(NameToStructProperty->KeyProp),
			TEXT("TMap<FName,FStruct> key should reflect as FNameProperty")));
		ASSERT_THAT(IsNotNull(CastField<FStructProperty>(NameToStructProperty->ValueProp),
			TEXT("TMap<FName,FStruct> value should reflect as FStructProperty")));
		ASSERT_THAT(IsNotNull(CastField<FStructProperty>(StructToStructProperty->KeyProp),
			TEXT("TMap<FStruct,FStruct> key should reflect as FStructProperty")));
		ASSERT_THAT(IsNotNull(CastField<FStructProperty>(StructToStructProperty->ValueProp),
			TEXT("TMap<FStruct,FStruct> value should reflect as FStructProperty")));
		ASSERT_THAT(IsNotNull(CastField<FStructProperty>(StructToStringProperty->KeyProp),
			TEXT("TMap<FStruct,FString> key should reflect as FStructProperty")));
		ASSERT_THAT(IsNotNull(CastField<FStrProperty>(StructToStringProperty->ValueProp),
			TEXT("TMap<FStruct,FString> value should reflect as FStrProperty")));
		ASSERT_THAT(IsNotNull(CastField<FStructProperty>(StructToNameProperty->KeyProp),
			TEXT("TMap<FStruct,FName> key should reflect as FStructProperty")));
		ASSERT_THAT(IsNotNull(CastField<FNameProperty>(StructToNameProperty->ValueProp),
			TEXT("TMap<FStruct,FName> value should reflect as FNameProperty")));
		ASSERT_THAT(IsNotNull(CastField<FStructProperty>(StructToObjectProperty->KeyProp),
			TEXT("TMap<FStruct,UObject> key should reflect as FStructProperty")));
		ASSERT_THAT(IsNotNull(CastField<FObjectProperty>(StructToObjectProperty->ValueProp),
			TEXT("TMap<FStruct,UObject> value should reflect as FObjectProperty")));

		FActorTestSpawner Spawner;
		Spawner.InitializeGameSubsystems();
		ASSERT_THAT(IsTrue(ScriptClass->IsChildOf(AActor::StaticClass())));
		AActor* Actor = &Spawner.SpawnActorAt<AActor>(FVector::ZeroVector, FRotator::ZeroRotator, FActorSpawnParameters(), ScriptClass);
		ASSERT_THAT(IsNotNull(Actor, TEXT("UStruct map key/value shape actor should spawn")));
		if (Actor == nullptr)
		{
			return;
		}
		ASSERT_THAT(IsTrue(BeginStructMapMembersActorPlay(Runtime, *Actor)));

		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("NameFindWorked"), true,
			TEXT("TMap<FName,FStruct>.Find should copy struct values"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FIntProperty, int32>(*TestRunner, Actor, TEXT("NameFoundScore"), 11,
			TEXT("TMap<FName,FStruct>.Find should preserve int fields"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("StructStructContains"), true,
			TEXT("TMap<FStruct,FStruct>.Contains should use hashable struct key equality"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("StructStructFindWorked"), true,
			TEXT("TMap<FStruct,FStruct>.Find should work with equivalent struct keys"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FIntProperty, int32>(*TestRunner, Actor, TEXT("StructStructFoundScore"), 21,
			TEXT("TMap<FStruct,FStruct>.Find should preserve struct value fields"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("StructStructOverwriteWorked"), true,
			TEXT("TMap<FStruct,FStruct>.Add should overwrite equivalent struct keys"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("StructStringFindWorked"), true,
			TEXT("TMap<FStruct,FString>.Find should work with struct keys"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FStrProperty, FString>(*TestRunner, Actor, TEXT("StructStringFound"), FString(TEXT("StringValue")),
			TEXT("TMap<FStruct,FString>.Find should copy string values"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("StructNameFindWorked"), true,
			TEXT("TMap<FStruct,FName>.Find should work with struct keys"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FNameProperty, FName>(*TestRunner, Actor, TEXT("StructNameFound"), FName(TEXT("NameValue")),
			TEXT("TMap<FStruct,FName>.Find should copy name values"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("StructObjectFindWorked"), true,
			TEXT("TMap<FStruct,UObject>.Find should work with struct keys"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FIntProperty, int32>(*TestRunner, Actor, TEXT("StructObjectFoundValue"), 77,
			TEXT("TMap<FStruct,UObject>.Find should copy object references"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("StructRemoveWorked"), true,
			TEXT("TMap<FStruct,FStruct>.Remove should remove equivalent struct keys"))));

		int32 Count = 0;
		ASSERT_THAT(IsTrue(GetMapNumByPath(*TestRunner, Actor, TEXT("NameToStruct"), Count),
			TEXT("TMap<FName,FStruct> count should be readable")));
		ASSERT_THAT(AreEqual(1, Count, TEXT("TMap<FName,FStruct> should contain one entry")));
		ASSERT_THAT(IsTrue(GetMapNumByPath(*TestRunner, Actor, TEXT("StructToStruct"), Count),
			TEXT("TMap<FStruct,FStruct> count should be readable")));
		ASSERT_THAT(AreEqual(1, Count, TEXT("TMap<FStruct,FStruct> should contain one entry after remove")));

		const FStructProperty* NameMapStructValueProperty = nullptr;
		const void* NameMapValueAddress = nullptr;
		ASSERT_THAT(IsTrue(GetMapStructValueByPath<FNameProperty, FName>(
			*TestRunner,
			Actor,
			TEXT("NameToStruct"),
			FName(TEXT("Primary")),
			NameMapStructValueProperty,
			NameMapValueAddress),
			TEXT("TMap<FName,FStruct> value should be readable by key")));
		if (NameMapStructValueProperty == nullptr || NameMapStructValueProperty->Struct == nullptr || NameMapValueAddress == nullptr)
		{
			return;
		}

		FIntProperty* ScoreProperty = FindFProperty<FIntProperty>(NameMapStructValueProperty->Struct, TEXT("Score"));
		FStrProperty* LabelProperty = FindFProperty<FStrProperty>(NameMapStructValueProperty->Struct, TEXT("Label"));
		ASSERT_THAT(IsNotNull(ScoreProperty, TEXT("TMap<FName,FStruct> value should expose Score")));
		ASSERT_THAT(IsNotNull(LabelProperty, TEXT("TMap<FName,FStruct> value should expose Label")));
		if (ScoreProperty == nullptr || LabelProperty == nullptr)
		{
			return;
		}
		ASSERT_THAT(AreEqual(11, ScoreProperty->GetPropertyValue_InContainer(NameMapValueAddress),
			TEXT("TMap<FName,FStruct> reflected value should preserve int fields")));
		ASSERT_THAT(AreEqual(FString(TEXT("NamePrimary")), LabelProperty->GetPropertyValue_InContainer(NameMapValueAddress),
			TEXT("TMap<FName,FStruct> reflected value should preserve string fields")));
	}
};

TEST_CASE("AngelscriptBind.Game.UStructMapMembersCoverage.UStructExtendedMapMemberPermutationMatrix", "[Game][UStructMapMembersCoverage]")
{
	FBindFixture_RuntimeUStructMapMembersCoverageTests_UStructMapMembersCoverage_0 FixtureInstance;
	FixtureInstance.UStructExtendedMapMemberPermutationMatrix();
}
TEST_CASE("AngelscriptBind.Game.UStructMapMembersCoverage.UStructMapKeyValueShapeMatrix", "[Game][UStructMapMembersCoverage]")
{
	FBindFixture_RuntimeUStructMapMembersCoverageTests_UStructMapMembersCoverage_0 FixtureInstance;
	FixtureInstance.UStructMapKeyValueShapeMatrix();
}


#endif
