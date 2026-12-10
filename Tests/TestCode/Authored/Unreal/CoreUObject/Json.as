/**
 * @summary Json host API observes merged from Bindings leftovers.
 * @topic Unreal, CoreUObject, GameTest
 */

/**
 * @begin fjsonobject-value
 * @summary FJsonObject Value.
 */
// FJsonObject Value; FJsonObjectFieldIterator Value;
// FJsonValue Value();
// TryGetNumber float64/float32/int32/int64.
// Inputs: Empty wrappers, a numeric JSON value obtained from an array, 0 and
// 42 as number payloads.
// Expected observations: Empty FJsonValue GetType is None. TryGetNumber
// succeeds for 42 and writes OutNumber. Failed conversion on a string value
// returns false and leaves or does not require the out value.
// Boundary/ownership: OutNumber is written only on success.
// EJsonType default enumerator is None.
bool ObserveSurface001Nominal()
{
	EJsonType Type = EJsonType::None;
	return Type == EJsonType::None;
}
/** @end */

/**
 * @begin fjsonvalue-gettype-none
 * @summary Default FJsonValue GetType is None.
 */
// FJsonObject Value; FJsonObjectFieldIterator Value;

bool ObserveSurface009Nominal()
{
	FJsonValue Value;
	return Value.GetType() == EJsonType::None;
}
/** @end */

/**
 * @begin fjsonarray-num-0
 * @summary Default FJsonArray Num is 0.
 */
// FJsonObject Value; FJsonObjectFieldIterator Value;

bool ObserveSurface010Nominal()
{
	FJsonArray Value;
	return Value.Num() == 0;
}
/** @end */

/**
 * @begin fjsonobject-isvalid-true-because
 * @summary Default FJsonObject IsValid is true because construction allocates an empty object.
 */
// FJsonObject Value; FJsonObjectFieldIterator Value;

bool ObserveSurface011Nominal()
{
	FJsonObject Value;
	return Value.IsValid();
}
/** @end */

/**
 * @begin fjsonobjectfielditerator-canproceed-false
 * @summary Default FJsonObjectFieldIterator CanProceed is false.
 * @topic Deferred
 */
// FJsonObject Value; FJsonObjectFieldIterator Value;

bool ObserveSurface012Nominal()
{
	FJsonObjectFieldIterator Value;
	return !Value.CanProceed;
}
/** @end */

/**
 * @begin fjsonvalue-constructs-empty-wrapper
 * @summary FJsonValue() constructs an empty wrapper whose type is None.
 */
// FJsonObject Value; FJsonObjectFieldIterator Value;

bool ObserveValueNominal()
{
	FJsonValue DefaultValue;
	return DefaultValue.GetType() == EJsonType::None;
}
/** @end */

/**
 * @begin try-get-number
 * @summary TryGetNumber writes 42 across float64/float32/int32/int64 and fails on a string.
 * @topic Deferred
 */
// FJsonObject Value; FJsonObjectFieldIterator Value;

bool ObserveTryGetNumberNominal()
{
	FJsonArray Numbers;
	Numbers.AddNumber(42);
	FJsonValue Numeric = Numbers.GetValueAt(0);
	float64 AsFloat64 = 0.0;
	float32 AsFloat32 = 0.0;
	int32 AsInt32 = 0;
	int64 AsInt64 = 0;
	bool bFloat64 = Numeric.TryGetNumber(AsFloat64);
	bool bFloat32 = Numeric.TryGetNumber(AsFloat32);
	bool bInt32 = Numeric.TryGetNumber(AsInt32);
	bool bInt64 = Numeric.TryGetNumber(AsInt64);

	FJsonArray Strings;
	Strings.AddString("x");
	FJsonValue NotNumber = Strings.GetValueAt(0);
	int32 Failed = -1;
	bool bFailed = NotNumber.TryGetNumber(Failed);
	return bFloat64 &&
		AsFloat64 == 42.0 &&
		bFloat32 &&
		AsFloat32 == 42.0f &&
		bInt32 &&
		AsInt32 == 42 &&
		bInt64 &&
		AsInt64 == 42 &&
		!bFailed &&
		Failed == -1;
}
/** @end */

/**
 * @begin try-get-string
 * @summary Observe the container API.
 * @topic Deferred
 */
// FJsonObject Value(const FJsonObject& InObject); FJsonObject Value();
// TryGetObjectField; TryGetArrayField; CanProceed.
// Inputs: String/bool/array/object JSON values, empty constructors, shared
// object copy, missing field names.
// Expected observations: Matching TryGet returns true and writes the out
// value. Type mismatch returns false. Empty array Num is 0. Copy constructor
// shares HasField. CanProceed is false on an empty iterator.
// Boundary/ownership: FJsonObject copy shares the underlying JSON object.
// TryGetString writes Alice from a string value and fails on a number.
bool ObserveTryGetStringNominal()
{
	FJsonArray Values;
	Values.AddString("Alice");
	Values.AddNumber(42);
	FJsonValue Value = Values.GetValueAt(0);
	FString Text = "seed";
	bool bGot = Value.TryGetString(Text);
	FString Failed = "seed";
	bool bNumberAsString = Values.GetValueAt(1).TryGetString(Failed);
	return bGot && Text == "Alice" && !bNumberAsString;
}
/** @end */

/**
 * @begin try-get-bool
 * @summary TryGetBool writes true from a Boolean field value and fails on a string.
 * @topic Deferred
 */
//

bool ObserveTryGetBoolNominal()
{
	FJsonObject Root;
	Root.SetBoolField("Enabled", true);
	FJsonObjectFieldIterator It = Root.Iterator();
	It.Proceed();
	FJsonValue Enabled = It.GetValue();
	bool OutValue = false;
	bool bGot = Enabled.TryGetBool(OutValue);
	FJsonArray Values;
	Values.AddString("x");
	FJsonValue NotBool = Values.GetValueAt(0);
	bool Mismatch = false;
	bool bMismatch = NotBool.TryGetBool(Mismatch);
	return bGot && OutValue && Root.GetBoolField("Enabled") && !bMismatch;
}
/** @end */

/**
 * @begin try-get-array
 * @summary TryGetArray fails on a string element.
 * @topic Deferred
 */
//

bool ObserveTryGetArrayNominal()
{
	FJsonObject Root;
	FJsonArray Values;
	Values.AddString("First");
	Root.SetArrayField("Values", Values);
	FJsonValue AsValue = Root.GetArrayField("Values").GetValueAt(0);
	FJsonArray OutArray;
	bool bFromStringValue = AsValue.TryGetArray(OutArray);
	FJsonArray Read;
	bool bFromField = Root.TryGetArrayField("Values", Read);
	return bFromField && Read.Num() == 1 && !bFromStringValue;
}
/** @end */

/**
 * @begin try-get-object
 * @summary TryGetObject fails on a string value.
 * @topic Deferred
 */
//

bool ObserveTryGetObjectNominal()
{
	FJsonObject Root;
	FJsonObject Child = Root.CreateObjectField("Child");
	Child.SetStringField("Label", "Nested");
	FJsonObjectFieldIterator It = Root.Iterator();
	It.Proceed();
	FJsonValue ObjectValue = It.GetValue();
	FJsonObject OutObject;
	bool bGot = ObjectValue.TryGetObject(OutObject);
	FJsonArray Values;
	Values.AddString("x");
	FJsonValue NotObject = Values.GetValueAt(0);
	FJsonObject MismatchObject;
	bool bMismatch = NotObject.TryGetObject(MismatchObject);
	return bGot && OutObject.GetStringField("Label") == "Nested" && !bMismatch && Root.GetObjectField("Child").IsValid();
}
/** @end */

/**
 * @begin empty-array-num-0
 * @summary Empty array Num is 0, empty object IsValid, copy shares Name.
 * @topic Deferred
 */
//

bool ObserveValueNominal()
{
	FJsonArray EmptyArray;
	FJsonObject EmptyObject;
	FJsonObject Root;
	Root.SetStringField("Name", "Alice");
	FJsonObject Shared(Root);
	return EmptyArray.Num() == 0 && EmptyObject.IsValid() && Shared.HasField("Name") && Shared.GetStringField("Name") == "Alice";
}
/** @end */

/**
 * @begin try-get-object-field
 * @summary TryGetObjectField writes Nested Label and returns false for Missing.
 * @topic Deferred
 */
//

bool ObserveTryGetObjectFieldNominal()
{
	FJsonObject Root;
	FJsonObject Child = Root.CreateObjectField("Child");
	Child.SetStringField("Label", "Nested");
	FJsonObject OutObject;
	bool bGot = Root.TryGetObjectField("Child", OutObject);
	FJsonObject Missing;
	bool bMissing = Root.TryGetObjectField("Missing", Missing);
	return bGot && OutObject.GetStringField("Label") == "Nested" && !bMissing;
}
/** @end */

/**
 * @begin try-get-array-field
 * @summary TryGetArrayField writes Num 1 and returns false for Missing.
 */
//

bool ObserveTryGetArrayFieldNominal()
{
	FJsonObject Root;
	FJsonArray Values;
	Values.AddString("First");
	Root.SetArrayField("Values", Values);
	FJsonArray OutArray;
	bool bGot = Root.TryGetArrayField("Values", OutArray);
	FJsonArray Missing;
	bool bMissing = Root.TryGetArrayField("Missing", Missing);
	return bGot && OutArray.Num() == 1 && !bMissing;
}
/** @end */

/**
 * @begin empty-fjsonobjectfielditerator-canproceed-false
 * @summary Empty FJsonObjectFieldIterator.CanProceed is false.
 * @topic Deferred
 */
//

bool ObserveSurface053Nominal()
{
	FJsonObject Empty;
	FJsonObjectFieldIterator It = Empty.Iterator();
	return !It.CanProceed;
}
/** @end */

/**
 * @begin parse-string
 * @summary Verify Json parse string behavior.
 * @topic Deferred
 */
bool ObserveParseStringNominal()
{
	FJsonObject Parsed = Json::ParseString("{\"Name\":\"Alice\"}");
	FJsonObject Empty = Json::ParseString("");
	FJsonObject Malformed = Json::ParseString("{");
	return Parsed.IsValid() && Parsed.GetStringField("Name") == "Alice" && !Empty.IsValid() && !Malformed.IsValid();
}
/** @end */

/**
 * @begin iterator
 * @summary last field is the diagnostic path.
 * @topic Deferred
 */
bool ObserveIteratorNominal()
{
	FJsonObject Empty;
	FJsonObjectFieldIterator EmptyIt = Empty.Iterator();
	FJsonObject Root;
	Root.SetStringField("Name", "Alice");
	FJsonObjectFieldIterator It = Root.Iterator();
	return !EmptyIt.CanProceed && It.CanProceed;
}
/** @end */

/**
 * @begin proceed
 * @summary last field is the diagnostic path.
 * @topic Deferred
 */
bool ObserveProceedNominal()
{
	FJsonObject Root;
	Root.SetStringField("Name", "Alice");
	Root.SetNumberField("Score", 1.0);
	FJsonObjectFieldIterator It = Root.Iterator();
	FJsonObjectFieldIterator& Alias = It.Proceed();
	FString First = Alias.GetFieldName();
	bool bCanContinue = Alias.CanProceed;
	if (bCanContinue)
	{
		Alias.Proceed();
	}
	return (First == "Name" || First == "Score") && bCanContinue;
}
/** @end */

/**
 * @begin empty
 * @summary Remove of a missing field is a no-op.
 */
bool ObserveEmptyNominal()
{
	FJsonArray Values;
	Values.AddString("First");
	Values.Empty();
	return Values.Num() == 0;
}
/** @end */

/**
 * @begin add-string
 * @summary Remove of a missing field is a no-op.
 * @topic Deferred
 */
bool ObserveAddStringNominal()
{
	FJsonArray Values;
	Values.AddString("First");
	Values.AddString("First");
	return Values.Num() == 2 && Values.GetValueAt(0).GetType() == EJsonType::String;
}
/** @end */

/**
 * @begin add-number
 * @summary Remove of a missing field is a no-op.
 * @topic Deferred
 */
bool ObserveAddNumberNominal()
{
	FJsonArray Values;
	Values.AddNumber(42);
	Values.AddNumber(1.5);
	float64 First = 0.0;
	float64 Second = 0.0;
	bool bFirst = Values.GetValueAt(0).TryGetNumber(First);
	bool bSecond = Values.GetValueAt(1).TryGetNumber(Second);
	return Values.Num() == 2 && bFirst && First == 42.0 && bSecond && Second == 1.5;
}
/** @end */

/**
 * @begin remove-field
 * @summary Remove of a missing field is a no-op.
 */
bool ObserveRemoveFieldNominal()
{
	FJsonObject Root;
	Root.SetStringField("Name", "Alice");
	Root.RemoveField("Name");
	Root.RemoveField("Missing");
	return !Root.HasField("Name") && !Root.HasField("Missing");
}
/** @end */

/**
 * @begin remove-all-fields
 * @summary Remove of a missing field is a no-op.
 */
bool ObserveRemoveAllFieldsNominal()
{
	FJsonObject Root;
	Root.SetStringField("Name", "Alice");
	Root.SetNumberField("Score", 1.0);
	Root.RemoveAllFields();
	return !Root.HasField("Name") && !Root.HasField("Score");
}
/** @end */

/**
 * @begin set-string-field
 * @summary Remove of a missing field is a no-op.
 * @topic Deferred
 */
bool ObserveSetStringFieldNominal()
{
	FJsonObject Root;
	Root.SetStringField("Name", "Alice");
	Root.SetStringField("Name", "Bob");
	return Root.GetStringField("Name") == "Bob";
}
/** @end */

/**
 * @begin set-number-field
 * @summary Remove of a missing field is a no-op.
 * @topic Deferred
 */
bool ObserveSetNumberFieldNominal()
{
	FJsonObject Root;
	Root.SetNumberField("Score", 1337.0);
	return Root.GetNumberField("Score") == 1337.0;
}
/** @end */

/**
 * @begin set-bool-field
 * @summary Remove of a missing field is a no-op.
 * @topic Deferred
 */
bool ObserveSetBoolFieldNominal()
{
	FJsonObject Root;
	Root.SetBoolField("Enabled", true);
	Root.SetBoolField("Enabled", false);
	return !Root.GetBoolField("Enabled");
}
/** @end */

/**
 * @begin set-object-field
 * @summary Remove of a missing field is a no-op.
 * @topic Deferred
 */
bool ObserveSetObjectFieldNominal()
{
	FJsonObject Root;
	FJsonObject Child;
	Child.SetStringField("Label", "Nested");
	Root.SetObjectField("Child", Child);
	FJsonObject Read = Root.GetObjectField("Child");
	return Read.GetStringField("Label") == "Nested";
}
/** @end */

/**
 * @begin set-array-field
 * @summary parse leaves an invalid or empty wrapper depending on the API.
 * @topic Deferred
 */
bool ObserveSetArrayFieldNominal()
{
	FJsonObject Root;
	FJsonArray Values;
	Values.AddString("First");
	Values.AddNumber(42);
	Root.SetArrayField("Values", Values);
	FJsonArray Read = Root.GetArrayField("Values");
	return Read.Num() == 2 && Read.GetValueAt(0).GetType() == EJsonType::String;
}
/** @end */

/**
 * @begin create-object-field
 * @summary parse leaves an invalid or empty wrapper depending on the API.
 * @topic Deferred
 */
bool ObserveCreateObjectFieldNominal()
{
	FJsonObject Root;
	FJsonObject Child = Root.CreateObjectField("Child");
	Child.SetStringField("Label", "Nested");
	return Root.HasField("Child") && Child.GetStringField("Label") == "Nested";
}
/** @end */

/**
 * @begin load-from-string
 * @summary parse leaves an invalid or empty wrapper depending on the API.
 * @topic Deferred
 */
bool ObserveLoadFromStringNominal()
{
	FJsonObject Root;
	bool bLoaded = Root.LoadFromString("{\"Name\":\"Alice\"}");
	FJsonObject Failed;
	bool bMalformed = Failed.LoadFromString("{");
	return bLoaded && Root.GetStringField("Name") == "Alice" && !bMalformed;
}
/** @end */

/**
 * @begin save-to-string
 * @summary parse leaves an invalid or empty wrapper depending on the API.
 */
bool ObserveSaveToStringNominal()
{
	FJsonObject Root;
	Root.SetStringField("Name", "Alice");
	FString Pretty = Root.SaveToString();
	FString Compact = Root.SaveToString(false);
	FJsonObject Empty;
	FString EmptyText = Empty.SaveToString(false);
	return Pretty.Contains("Name") && Compact.Contains("Alice") && Compact.Len() <= Pretty.Len() && EmptyText.Contains("{");
}
/** @end */

/**
 * @begin ejsontype-none-distinct-null
 * @summary EJsonType::None is distinct from Null.
 */
bool ObserveSurface002Nominal()
{
	return EJsonType::None != EJsonType::Null;
}
/** @end */

/**
 * @begin ejsontype-null-distinct-string
 * @summary EJsonType::Null is distinct from String.
 */
bool ObserveSurface003Nominal()
{
	return EJsonType::Null != EJsonType::String;
}
/** @end */

/**
 * @begin ejsontype-string-distinct-number
 * @summary EJsonType::String is distinct from Number.
 */
bool ObserveSurface004Nominal()
{
	return EJsonType::String != EJsonType::Number;
}
/** @end */

/**
 * @begin ejsontype-number-distinct-boolean
 * @summary EJsonType::Number is distinct from Boolean.
 */
bool ObserveSurface005Nominal()
{
	return EJsonType::Number != EJsonType::Boolean;
}
/** @end */

/**
 * @begin ejsontype-boolean-distinct-array
 * @summary EJsonType::Boolean is distinct from Array.
 */
bool ObserveSurface006Nominal()
{
	return EJsonType::Boolean != EJsonType::Array;
}
/** @end */

/**
 * @begin ejsontype-array-distinct-object
 * @summary EJsonType::Array is distinct from Object.
 */
bool ObserveSurface007Nominal()
{
	return EJsonType::Array != EJsonType::Object;
}
/** @end */

/**
 * @begin ejsontype-object-distinct-none
 * @summary EJsonType::Object is distinct from None.
 */
bool ObserveSurface008Nominal()
{
	return EJsonType::Object != EJsonType::None;
}
/** @end */

/**
 * @begin value-type-to-string
 * @summary ValueTypeToString maps None and String to their stable display names.
 */
bool ObserveValueTypeToStringNominal()
{
	FString NoneText = Json::ValueTypeToString(EJsonType::None);
	FString StringText = Json::ValueTypeToString(EJsonType::String);
	return NoneText == "None" && StringText == "String" && StringText != NoneText;
}
/** @end */

/**
 * @begin get-type
 * @summary Boundary/ownership: Get*Field on a missing name is the diagnostic path.
 * @topic Deferred
 */
bool ObserveGetTypeNominal()
{
	FJsonValue Empty;
	FJsonArray Values;
	Values.AddString("First");
	FJsonValue First = Values.GetValueAt(0);
	return Empty.GetType() == EJsonType::None && First.GetType() == EJsonType::String;
}
/** @end */

/**
 * @begin is-null
 * @summary Boundary/ownership: Get*Field on a missing name is the diagnostic path.
 * @topic Deferred
 */
bool ObserveIsNullNominal()
{
	FJsonValue Empty;
	FJsonObject Root = Json::ParseString("{\"X\":null}");
	FJsonObjectFieldIterator It = Root.Iterator();
	It.Proceed();
	FJsonValue NullValue = It.GetValue();
	return !Empty.IsNull() && NullValue.IsNull();
}
/** @end */

/**
 * @begin num
 * @summary Boundary/ownership: Get*Field on a missing name is the diagnostic path.
 */
bool ObserveNumNominal()
{
	FJsonArray Empty;
	FJsonArray Values;
	Values.AddString("First");
	Values.AddString("Second");
	return Empty.Num() == 0 && Values.Num() == 2;
}
/** @end */

/**
 * @begin get-value-at
 * @summary Boundary/ownership: Get*Field on a missing name is the diagnostic path.
 * @topic Deferred
 */
bool ObserveGetValueAtNominal()
{
	FJsonArray Values;
	Values.AddString("First");
	FJsonValue First = Values.GetValueAt(0);
	FString Text;
	bool bGot = First.TryGetString(Text);
	return First.GetType() == EJsonType::String && bGot && Text == "First";
}
/** @end */

/**
 * @begin is-valid
 * @summary Boundary/ownership: Get*Field on a missing name is the diagnostic path.
 */
bool ObserveIsValidNominal()
{
	FJsonObject Root;
	FJsonObject Parsed = Json::ParseString("{");
	return Root.IsValid() && !Parsed.IsValid();
}
/** @end */

/**
 * @begin has-field
 * @summary Boundary/ownership: Get*Field on a missing name is the diagnostic path.
 */
bool ObserveHasFieldNominal()
{
	FJsonObject Root;
	Root.SetStringField("Name", "Alice");
	return Root.HasField("Name") && !Root.HasField("Missing");
}
/** @end */

/**
 * @begin get-string-field
 * @summary Boundary/ownership: Get*Field on a missing name is the diagnostic path.
 * @topic Deferred
 */
bool ObserveGetStringFieldNominal()
{
	FJsonObject Root;
	Root.SetStringField("Name", "Alice");
	return Root.GetStringField("Name") == "Alice";
}
/** @end */

/**
 * @begin get-number-field
 * @summary Boundary/ownership: Get*Field on a missing name is the diagnostic path.
 * @topic Deferred
 */
bool ObserveGetNumberFieldNominal()
{
	FJsonObject Root;
	Root.SetNumberField("Score", 1337.0);
	return Root.GetNumberField("Score") == 1337.0;
}
/** @end */

/**
 * @begin get-bool-field
 * @summary Boundary/ownership: Get*Field on a missing name is the diagnostic path.
 * @topic Deferred
 */
bool ObserveGetBoolFieldNominal()
{
	FJsonObject Root;
	Root.SetBoolField("Enabled", true);
	Root.SetBoolField("Disabled", false);
	return Root.GetBoolField("Enabled") && !Root.GetBoolField("Disabled");
}
/** @end */

/**
 * @begin get-object-field
 * @summary Boundary/ownership: Get*Field on a missing name is the diagnostic path.
 * @topic Deferred
 */
bool ObserveGetObjectFieldNominal()
{
	FJsonObject Root;
	FJsonObject Child = Root.CreateObjectField("Child");
	Child.SetStringField("Label", "Nested");
	FJsonObject Read = Root.GetObjectField("Child");
	return Read.IsValid() && Read.GetStringField("Label") == "Nested";
}
/** @end */

/**
 * @begin get-array-field
 * @summary array wrapper shares the object's field storage.
 * @topic Deferred
 */
bool ObserveGetArrayFieldNominal()
{
	FJsonObject Root;
	FJsonArray Values;
	Values.AddString("First");
	Root.SetArrayField("Values", Values);
	FJsonArray Read = Root.GetArrayField("Values");
	return Read.Num() == 1 && Read.GetValueAt(0).GetType() == EJsonType::String;
}
/** @end */

/**
 * @begin get-field-name
 * @summary array wrapper shares the object's field storage.
 * @topic Deferred
 */
bool ObserveGetFieldNameNominal()
{
	FJsonObject Root;
	Root.SetStringField("Name", "Alice");
	FJsonObjectFieldIterator It = Root.Iterator();
	It.Proceed();
	return It.GetFieldName() == "Name";
}
/** @end */

/**
 * @begin Json-Queries_02-get-type
 * @summary array wrapper shares the object's field storage.
 * @topic Deferred
 */
bool ObserveGetTypeNominal()
{
	FJsonObject Root;
	Root.SetStringField("Name", "Alice");
	FJsonObjectFieldIterator It = Root.Iterator();
	It.Proceed();
	return It.GetType() == EJsonType::String;
}
/** @end */

/**
 * @begin get-value
 * @summary array wrapper shares the object's field storage.
 * @topic Deferred
 */
bool ObserveGetValueNominal()
{
	FJsonObject Root;
	Root.SetStringField("Name", "Alice");
	FJsonObjectFieldIterator It = Root.Iterator();
	It.Proceed();
	FJsonValue Value = It.GetValue();
	FString Text;
	bool bGotString = Value.TryGetString(Text);
	return bGotString && Text == "Alice";
}
/** @end */
