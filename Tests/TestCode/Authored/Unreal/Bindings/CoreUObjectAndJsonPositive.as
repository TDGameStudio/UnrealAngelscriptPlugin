/**
 * @summary Migrated unique Bindings CoreUObjectAndJsonPositive scenarios (6 cases).
 * @topic Unreal, Bindings, GameTest
 */

/**
 * @begin json-conversion-and-formatting-01
 * @summary Observe Json::ParseString success and failure. The bool return is the runner-readable oracle.
 */
// Alice. Malformed text yields an invalid wrapper.
// Boundary/ownership: ParseString returns a wrapper; failure does not throw
// in the nominal API, it returns invalid.

namespace TS_Json_ConversionAndFormatting_01
{
	bool Observe_ParseString_Nominal()
	{
		FJsonObject Parsed = Json::ParseString("{\"Name\":\"Alice\"}");
		FJsonObject Empty = Json::ParseString("");
		FJsonObject Malformed = Json::ParseString("{");
		return Parsed.IsValid() && Parsed.GetStringField("Name") == "Alice" && !Empty.IsValid() && !Malformed.IsValid();
	}
}
/** @end */

/**
 * @begin json-mutation-and-lifecycle-02
 * @summary Observe array-field storage, nested object creation, and load/save round-trip including pretty-print omission. Each function returns the exact comparison for the C++ runner.
 * @topic Deferred
 */
// malformed "{", and bPrettyPrint false.
// Expected observations: CreateObjectField returns a valid nested object.
// LoadFromString succeeds for object text and fails for malformed text.
// SaveToString contains Name. Compact save is shorter or equal vs pretty.
// Boundary/ownership: LoadFromString replaces this object's fields. Failed
// parse leaves an invalid or empty wrapper depending on the API.

namespace TS_Json_MutationAndLifecycle_02
{
	bool Observe_SetArrayField_Nominal()
	{
		FJsonObject Root;
		FJsonArray Values;
		Values.AddString("First");
		Values.AddNumber(42);
		Root.SetArrayField("Values", Values);
		FJsonArray Read = Root.GetArrayField("Values");
		return Read.Num() == 2 && Read.GetValueAt(0).GetType() == EJsonType::String;
	}

	bool Observe_CreateObjectField_Nominal()
	{
		FJsonObject Root;
		FJsonObject Child = Root.CreateObjectField("Child");
		Child.SetStringField("Label", "Nested");
		return Root.HasField("Child") && Child.GetStringField("Label") == "Nested";
	}

	bool Observe_LoadFromString_Nominal()
	{
		FJsonObject Root;
		bool bLoaded = Root.LoadFromString("{\"Name\":\"Alice\"}");
		FJsonObject Failed;
		bool bMalformed = Failed.LoadFromString("{");
		return bLoaded && Root.GetStringField("Name") == "Alice" && !bMalformed;
	}

	bool Observe_SaveToString_Nominal()
	{
		FJsonObject Root;
		Root.SetStringField("Name", "Alice");
		FString Pretty = Root.SaveToString();
		FString Compact = Root.SaveToString(false);
		FJsonObject Empty;
		FString EmptyText = Empty.SaveToString(false);
		return Pretty.Contains("Name") && Compact.Contains("Alice") && Compact.Len() <= Pretty.Len() && EmptyText.Contains("{");
	}
}
/** @end */

/**
 * @begin json-queries-01
 * @summary Observe JSON value type/null, array count/index, and object field getters. Each function returns the exact comparison for the C++ runner.
 * @topic Deferred
 */
// int32 FJsonArray.Num() const; FJsonValue FJsonArray.GetValueAt(int32 Index) const;
// bool FJsonObject.IsValid() const; bool FJsonObject.HasField(const FString& FieldName) const;
// GetStringField/GetNumberField/GetBoolField/GetObjectField.
// Inputs: Empty value/array/object, object with Name/Score/Enabled/Child,
// array of two strings, missing field name, index 0.
// Expected observations: Empty value type is None and IsNull is false unless
// explicitly null. Num matches appended elements. GetValueAt(0) is a string.
// HasField is true/false accordingly.
// Boundary/ownership: Get*Field on a missing name is the diagnostic path.

namespace TS_Json_Queries_01
{
	bool Observe_GetType_Nominal()
	{
		FJsonValue Empty;
		FJsonArray Values;
		Values.AddString("First");
		FJsonValue First = Values.GetValueAt(0);
		return Empty.GetType() == EJsonType::None && First.GetType() == EJsonType::String;
	}

	bool Observe_IsNull_Nominal()
	{
		FJsonValue Empty;
		FJsonObject Root = Json::ParseString("{\"X\":null}");
		FJsonObjectFieldIterator It = Root.Iterator();
		It.Proceed();
		FJsonValue NullValue = It.GetValue();
		return !Empty.IsNull() && NullValue.IsNull();
	}

	bool Observe_Num_Nominal()
	{
		FJsonArray Empty;
		FJsonArray Values;
		Values.AddString("First");
		Values.AddString("Second");
		return Empty.Num() == 0 && Values.Num() == 2;
	}

	bool Observe_GetValueAt_Nominal()
	{
		FJsonArray Values;
		Values.AddString("First");
		FJsonValue First = Values.GetValueAt(0);
		FString Text;
		bool bGot = First.TryGetString(Text);
		return First.GetType() == EJsonType::String && bGot && Text == "First";
	}

	bool Observe_IsValid_Nominal()
	{
		FJsonObject Root;
		FJsonObject Parsed = Json::ParseString("{");
		return Root.IsValid() && !Parsed.IsValid();
	}

	bool Observe_HasField_Nominal()
	{
		FJsonObject Root;
		Root.SetStringField("Name", "Alice");
		return Root.HasField("Name") && !Root.HasField("Missing");
	}

	bool Observe_GetStringField_Nominal()
	{
		FJsonObject Root;
		Root.SetStringField("Name", "Alice");
		return Root.GetStringField("Name") == "Alice";
	}

	bool Observe_GetNumberField_Nominal()
	{
		FJsonObject Root;
		Root.SetNumberField("Score", 1337.0);
		return Root.GetNumberField("Score") == 1337.0;
	}

	bool Observe_GetBoolField_Nominal()
	{
		FJsonObject Root;
		Root.SetBoolField("Enabled", true);
		Root.SetBoolField("Disabled", false);
		return Root.GetBoolField("Enabled") && !Root.GetBoolField("Disabled");
	}

	bool Observe_GetObjectField_Nominal()
	{
		FJsonObject Root;
		FJsonObject Child = Root.CreateObjectField("Child");
		Child.SetStringField("Label", "Nested");
		FJsonObject Read = Root.GetObjectField("Child");
		return Read.IsValid() && Read.GetStringField("Label") == "Nested";
	}

	void ExerciseExpectedFailure()
	{
		FJsonObject Root;
		FString Missing = Root.GetStringField("Missing");
	}
}
/** @end */

/**
 * @begin json-object-converter-namespace-and-global-functions-01
 * @summary Observe UStructToJsonObjectString and JsonObjectStringToUStruct round-trip, including default pretty-print omission. Each function returns the exact comparison for the C++ runner.
 */
// bool FJsonObjectConverter::JsonObjectStringToUStruct(...);
// Inputs: Payload Name=Alice Score=7, empty Result, CheckFlags/SkipFlags 0,
// malformed JSON as the failure path, and PrettyPrint false.
// Expected observations: Serialize succeeds and Result contains Alice.
// Deserialize into a default struct restores Score 7. Malformed JSON returns
// false.
// Boundary/ownership: Result/MaybeStruct are writebacks. The converter does
// not take ownership of the struct.

USTRUCT()
struct FTSJsonConverterRoundTripPayload
{
	UPROPERTY()
	FString Name = "Alice";

	UPROPERTY()
	int Score = 7;
}

namespace TS_JsonObjectConverter_NamespaceAndGlobalFunctions_01
{
	bool Observe_UStructToJsonObjectString_Nominal()
	{
		FTSJsonConverterRoundTripPayload Payload;
		FString Result;
		bool bSerialized = FJsonObjectConverter::UStructToJsonObjectString(Payload, Result);
		FString Compact;
		FJsonObjectConverter::UStructToJsonObjectString(Payload, Compact, 0, 0, 0, false);
		return bSerialized && Result.Contains("Alice") && Compact.Contains("Score");
	}

	bool Observe_JsonObjectStringToUStruct_Nominal()
	{
		FTSJsonConverterRoundTripPayload Payload;
		FString Json;
		FJsonObjectConverter::UStructToJsonObjectString(Payload, Json, 0, 0, 0, false);
		FTSJsonConverterRoundTripPayload Restored;
		Restored.Name = "";
		Restored.Score = 0;
		bool bDeserialized = FJsonObjectConverter::JsonObjectStringToUStruct(Json, Restored);
		FTSJsonConverterRoundTripPayload Failed;
		bool bMalformed = FJsonObjectConverter::JsonObjectStringToUStruct("{", Failed);
		return bDeserialized && Restored.Name == "Alice" && Restored.Score == 7 && !bMalformed;
	}
}
/** @end */

/**
 * @begin u-object-behavior-01
 * @summary Observe UObject editor/config/script-copy behavior, the canonical null handle, NewObject, and internal asset-literal helpers.
 * @topic Deferred
 */
// Runner owns mutation fixtures except NewObject / literal-asset helpers,
// which are the APIs under test.
// AS-facing API: bool UObject.Modify(bool bAlwaysMarkDirty = true);
// bool UObject.MarkPackageDirty() const;
// bool UObject.ImplementsInterface(const UClass InterfaceClass) const;
// void UObject.ReloadConfig();
// void UObject.CopyScriptPropertiesFrom(const UObject OtherObject);
// const UObject null;
// UObject NewObject(UObject Outer, const TSubclassOf<UObject>& Class, FName Name = NAME_None, bool bTransient = false);
// UObject __CreateLiteralAsset(UClass AssetClass, const FString& Name);
// void __PostLiteralAssetSetup(UObject Asset, const FString& Name);
// Inputs: Runner-owned UObject / carrier instances, default Modify omission vs
// false, UTexture2D and the script class, interface class UInterface,
// canonical null, NAME_None vs n"TSObjectNew", bTransient true/false, literal
// name "TSObjectLiteralAsset", and an empty TSubclassOf as the invalid-class
// diagnostic.
// Expected observations: returned bool is the exact comparison.
// Boundary/ownership: NewObject outer-owns the result. Empty Class throws.
// Literal helpers borrow AssetClass and copy Name. SetupOwner=Runner for
// mutation fixtures.

UCLASS()
class UTSObjectBehaviorCarrier : UObject
{
	UPROPERTY()
	int StoredValue = 7;
}

namespace TS_UObject_Behavior_01
{
	// UObject.Modify records a transaction snapshot; runner supplies the expected bools.
	bool Observe_Modify_Nominal(UObject Object, bool bExpectDefault, bool bExpectAlways, bool bExpectNotAlways)
	{
		if (Object is null)
		{
			throw("TS_UObject_Behavior_01 setup: required Object is null");
		}
		return Object.Modify() == bExpectDefault && Object.Modify(true) == bExpectAlways && Object.Modify(false) == bExpectNotAlways;
	}

	// MarkPackageDirty returns whether the package newly became dirty.
	bool Observe_MarkPackageDirty_Nominal(UObject Object, bool bExpectFirst, bool bExpectSecond)
	{
		if (Object is null)
		{
			throw("TS_UObject_Behavior_01 setup: required Object is null");
		}
		bool bFirst = Object.MarkPackageDirty();
		bool bSecond = Object.MarkPackageDirty();
		return bFirst == bExpectFirst && bSecond == bExpectSecond;
	}

	// ImplementsInterface is false for UInterface and UObject on a plain UObject.
	bool Observe_ImplementsInterface_Nominal(UObject Object)
	{
		if (Object is null)
		{
			throw("TS_UObject_Behavior_01 setup: required Object is null");
		}
		return !Object.ImplementsInterface(UInterface::StaticClass()) && !Object.ImplementsInterface(UObject::StaticClass());
	}

	// ReloadConfig returns after reload; class identity is unchanged.
	bool Observe_ReloadConfig_Nominal(UObject Object)
	{
		if (Object is null)
		{
			throw("TS_UObject_Behavior_01 setup: required Object is null");
		}
		UClass Before = Object.GetClass();
		Object.ReloadConfig();
		Object.ReloadConfig();
		return Object.GetClass() == Before && IsValid(Object);
	}

	// CopyScriptPropertiesFrom copies StoredValue from Source onto Target.
	bool Observe_CopyScriptPropertiesFrom_Nominal(UTSObjectBehaviorCarrier Source, UTSObjectBehaviorCarrier Target)
	{
		if (Source is null)
		{
			throw("TS_UObject_Behavior_01 setup: required Source is null");
		}
		if (Target is null)
		{
			throw("TS_UObject_Behavior_01 setup: required Target is null");
		}
		Source.StoredValue = 21;
		Target.StoredValue = 0;
		Target.CopyScriptPropertiesFrom(Source);
		return Target.StoredValue == 21 && Source.StoredValue == 21;
	}

	// Canonical null equals nullptr and fails IsValid.
	bool Observe_Surface047_Nominal()
	{
		UObject CanonicalNull = null;
		UObject ExplicitNull = nullptr;
		return CanonicalNull is null && CanonicalNull == ExplicitNull && !IsValid(null);
	}

	// NewObject returns a live object of the requested class and name.
	bool Observe_NewObject_Nominal()
	{
		UPackage Transient = GetTransientPackage();
		if (Transient is null)
		{
			throw("TS_UObject_Behavior_01 setup: required Transient package is null");
		}
		UObject Named = NewObject(Transient, UTexture2D::StaticClass(), n"TSObjectNew", true);
		UObject DefaultName = NewObject(Transient, UTexture2D::StaticClass());
		UObject NonTransient = NewObject(Transient, UTSObjectBehaviorCarrier::StaticClass(), n"TSObjectNewCarrier", false);
		UObject NullOuter = NewObject(nullptr, UTexture2D::StaticClass(), n"TSObjectNewNullOuter", true);
		return Named != nullptr && Named.GetName() == n"TSObjectNew" && Named.GetClass() == UTexture2D::StaticClass() && DefaultName != nullptr && NonTransient != nullptr && NullOuter != nullptr;
	}

	// __CreateLiteralAsset returns a live asset; repeating the same name reuses it.
	bool Observe___CreateLiteralAsset_Nominal()
	{
		UObject Asset = __CreateLiteralAsset(UTexture2D::StaticClass(), "TSObjectLiteralAsset");
		UObject Repeat = __CreateLiteralAsset(UTexture2D::StaticClass(), "TSObjectLiteralAsset");
		return Asset != nullptr && Repeat == Asset && Asset.GetClass() == UTexture2D::StaticClass();
	}

	// __PostLiteralAssetSetup returns after setup on a live literal asset.
	bool Observe___PostLiteralAssetSetup_Nominal()
	{
		UObject Asset = __CreateLiteralAsset(UTexture2D::StaticClass(), "TSObjectLiteralAssetSetup");
		if (Asset is null)
		{
			throw("TS_UObject_Behavior_01 setup: required literal Asset is null");
		}
		__PostLiteralAssetSetup(Asset, "TSObjectLiteralAssetSetup");
		__PostLiteralAssetSetup(Asset, "TSObjectLiteralAssetSetup");
		return Asset.GetClass() == UTexture2D::StaticClass() && IsValid(Asset);
	}

	void ExerciseExpectedFailure()
	{
		TSubclassOf<UObject> EmptyClass;
		UObject Created = NewObject(GetTransientPackage(), EmptyClass, n"TSObjectInvalidClass", true);
	}
}
/** @end */

/**
 * @begin u-object-queries-04
 * @summary Observe global package getters, script-name class lookup, global GetAllClasses, and FindObject overloads.
 * @topic Deferred
 */
// Runner owns the created object used for FindObject identity.
// AS-facing API: UPackage GetTransientPackage(); UPackage GetAngelscriptPackage();
// UClass FindClass(const FString& Name); void GetAllClasses(TArray<UClass>& OutClasses);
// UObject FindObject(const FString& Name);
// UObject FindObject(UObject Outer, const FString& Name);
// Inputs: Script names "UObject" and "Texture2D", runner-owned UObject path
// and short name, empty string, and a missing name.
// Expected observations: GetTransientPackage is non-null. GetAngelscriptPackage
// differs from the transient package. FindClass("Texture2D") matches
// UTexture2D::StaticClass(). Global GetAllClasses writes a non-empty list
// containing UTexture2D. FindObject by path and by outer+name finds the
// created object. Missing names return null.
// Boundary/ownership: Returned packages/classes/objects are borrowed engine
// handles. OutClasses is a caller-owned writeback.

namespace TS_UObject_Queries_04
{
	bool Observe_GetTransientPackage_Nominal()
	{
		UPackage Transient = GetTransientPackage();
		return Transient != nullptr;
	}

	bool Observe_GetAngelscriptPackage_Nominal()
	{
		UPackage ScriptPackage = GetAngelscriptPackage();
		return ScriptPackage != nullptr && ScriptPackage != GetTransientPackage();
	}

	bool Observe_FindClass_Nominal()
	{
		UClass TextureClass = FindClass("Texture2D");
		UClass ObjectClass = FindClass("UObject");
		UClass Missing = FindClass("DefinitelyMissingClass");
		UClass Empty = FindClass("");
		return TextureClass == UTexture2D::StaticClass() && ObjectClass == UObject::StaticClass() && Missing is null && Empty is null;
	}

	bool Observe_GetAllClasses_Nominal()
	{
		TArray<UClass> OutClasses;
		int32 Before = OutClasses.Num();
		GetAllClasses(OutClasses);
		int32 After = OutClasses.Num();
		bool bContainsTexture = false;
		for (int32 Index = 0; Index < OutClasses.Num(); ++Index)
		{
			if (OutClasses[Index] == UTexture2D::StaticClass())
			{
				bContainsTexture = true;
				break;
			}
		}
		return Before == 0 && After > 0 && bContainsTexture;
	}

	bool Observe_FindObject_Nominal(UObject Object)
	{
		if (Object is null)
		{
			throw("TS_UObject_Queries_04 setup: required Object is null");
		}
		UObject Outer = Object.GetOuter();
		FString PathName = Object.GetPathName();
		FString ShortName = Object.GetName().GetPlainNameString();
		UObject ByPath = FindObject(PathName);
		UObject ByOuterAndName = FindObject(Outer, ShortName);
		UObject Missing = FindObject("DefinitelyMissingObject");
		UObject MissingInOuter = FindObject(Outer, "DefinitelyMissingObject");
		UObject Empty = FindObject("");
		return ByPath == Object && ByOuterAndName == Object && Missing is null && MissingInOuter is null && Empty is null;
	}
}
/** @end */
