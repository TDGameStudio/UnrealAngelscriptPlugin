/**
 * @summary UEnum host API observes merged from Bindings leftovers.
 * @topic Unreal, CoreUObject, GameTest
 */

/**
 * @begin generate-enum-prefix
 * @summary mutate enumerator names.
 * @topic Deferred
 */
bool ObserveGenerateEnumPrefixNominal()
{
	UEnum EnumObject = Cast<UEnum>(FindObject("/Script/Engine.EAttachmentRule"));
	if (EnumObject == nullptr)
	{
		throw("TS_UEnum_Behavior_01 setup: required EAttachmentRule UEnum is null");
	}
	FString Prefix = EnumObject.GenerateEnumPrefix();
	FString Repeated = EnumObject.GenerateEnumPrefix();
	return Prefix.Len() > 0 && Repeated == Prefix;
}
/** @end */

/**
 * @begin eattachmentrule-enumerators-copy-assign
 * @summary EAttachmentRule enumerators copy and assign by value and stay distinct.
 */
bool ObserveSurface001Nominal()
{
	EAttachmentRule World = EAttachmentRule::KeepWorld;
	EAttachmentRule Relative = EAttachmentRule::KeepRelative;
	EAttachmentRule Snap = EAttachmentRule::SnapToTarget;
	EAttachmentRule Copied = World;
	bool bCopyEqualsSource = Copied == World;
	Copied = Relative;
	return bCopyEqualsSource &&
		Copied == Relative &&
		World == EAttachmentRule::KeepWorld &&
		World != Relative &&
		Relative != Snap &&
		World != Snap;
}
/** @end */

/**
 * @begin egetbynameflags-enumerators-copy-assign
 * @summary EGetByNameFlags enumerators copy and assign by value and stay distinct.
 */
bool ObserveSurface002Nominal()
{
	EGetByNameFlags None = EGetByNameFlags::None;
	EGetByNameFlags ErrorIfNotFound = EGetByNameFlags::ErrorIfNotFound;
	EGetByNameFlags CaseSensitive = EGetByNameFlags::CaseSensitive;
	EGetByNameFlags CheckAuthoredName = EGetByNameFlags::CheckAuthoredName;
	EGetByNameFlags Copied = None;
	bool bCopyEqualsNone = Copied == None;
	Copied = ErrorIfNotFound;
	return bCopyEqualsNone &&
		Copied == ErrorIfNotFound &&
		None != ErrorIfNotFound &&
		None != CaseSensitive &&
		None != CheckAuthoredName &&
		ErrorIfNotFound != CaseSensitive &&
		CaseSensitive != CheckAuthoredName;
}
/** @end */

/**
 * @begin get-name-by-index
 * @summary Observe UEnum get name by index behavior.
 * @topic Deferred
 */
// Inputs: UEnum for EAttachmentRule
// via FindObject("/Script/Engine.EAttachmentRule"),
// index 0 and last NumEnums()-1, KeepWorld name/string, missing
// "DefinitelyMissing", Flags None/CaseSensitive/CheckAuthoredName, and
// ErrorIfNotFound as the diagnostic flag.
// Expected observations: Index 0 returns a non-none name. GetIndexByName of
// that name round-trips to the same index. Invalid index/name returns none
// or INDEX_NONE under Flags None. Display text at 0 is non-empty.
// Boundary/ownership: Lookups copy FName/FString/FText. ErrorIfNotFound on a
// missing name is the diagnostic path. Missing UEnum is setup failure.
bool ObserveGetNameByIndexNominal()
{
	UEnum EnumObject = Cast<UEnum>(FindObject("/Script/Engine.EAttachmentRule"));
	if (EnumObject == nullptr)
	{
		throw("TS_UEnum_IndexAndIteration_01 setup: required EAttachmentRule UEnum is null");
	}
	int32 Num = EnumObject.NumEnums();
	FName First = EnumObject.GetNameByIndex(0);
	FName Last = EnumObject.GetNameByIndex(Num - 1);
	FName Invalid = EnumObject.GetNameByIndex(-1);
	FName PastEnd = EnumObject.GetNameByIndex(Num + 4);
	return !First.IsNone() && !Last.IsNone() && Invalid.IsNone() && PastEnd.IsNone();
}
/** @end */

/**
 * @begin get-index-by-name
 * @summary missing name is the diagnostic path.
 * @topic Deferred
 */
// Inputs: UEnum for EAttachmentRule

bool ObserveGetIndexByNameNominal()
{
	UEnum EnumObject = Cast<UEnum>(FindObject("/Script/Engine.EAttachmentRule"));
	if (EnumObject == nullptr)
	{
		throw("TS_UEnum_IndexAndIteration_01 setup: required EAttachmentRule UEnum is null");
	}
	FName FirstName = EnumObject.GetNameByIndex(0);
	int32 FirstIndex = EnumObject.GetIndexByName(FirstName);
	int32 FirstDefaultFlags = EnumObject.GetIndexByName(FirstName, EGetByNameFlags::None);
	int32 MissingIndex = EnumObject.GetIndexByName(FName("DefinitelyMissing"));
	int32 CaseIndex = EnumObject.GetIndexByName(FirstName, EGetByNameFlags::CaseSensitive);
	int32 AuthoredIndex = EnumObject.GetIndexByName(FirstName, EGetByNameFlags::CheckAuthoredName);
	return FirstIndex == 0 &&
		FirstDefaultFlags == 0 &&
		MissingIndex < 0 &&
		CaseIndex == 0 &&
		AuthoredIndex == 0;
}
/** @end */

/**
 * @begin get-name-string-by-index
 * @summary missing name is the diagnostic path.
 * @topic Deferred
 */
// Inputs: UEnum for EAttachmentRule

bool ObserveGetNameStringByIndexNominal()
{
	UEnum EnumObject = Cast<UEnum>(FindObject("/Script/Engine.EAttachmentRule"));
	if (EnumObject == nullptr)
	{
		throw("TS_UEnum_IndexAndIteration_01 setup: required EAttachmentRule UEnum is null");
	}
	FString First = EnumObject.GetNameStringByIndex(0);
	FString Invalid = EnumObject.GetNameStringByIndex(-1);
	FString Last = EnumObject.GetNameStringByIndex(EnumObject.NumEnums() - 1);
	return First.Len() > 0 && Invalid.IsEmpty() && Last.Len() > 0;
}
/** @end */

/**
 * @begin get-index-by-name-string
 * @summary missing name is the diagnostic path.
 * @topic Deferred
 */
// Inputs: UEnum for EAttachmentRule

bool ObserveGetIndexByNameStringNominal()
{
	UEnum EnumObject = Cast<UEnum>(FindObject("/Script/Engine.EAttachmentRule"));
	if (EnumObject == nullptr)
	{
		throw("TS_UEnum_IndexAndIteration_01 setup: required EAttachmentRule UEnum is null");
	}
	FString FirstString = EnumObject.GetNameStringByIndex(0);
	int32 FirstIndex = EnumObject.GetIndexByNameString(FirstString);
	int32 FirstNone = EnumObject.GetIndexByNameString(FirstString, EGetByNameFlags::None);
	int32 MissingIndex = EnumObject.GetIndexByNameString("DefinitelyMissing");
	int32 CaseIndex = EnumObject.GetIndexByNameString(FirstString, EGetByNameFlags::CaseSensitive);
	int32 AuthoredIndex = EnumObject.GetIndexByNameString(FirstString, EGetByNameFlags::CheckAuthoredName);
	return FirstIndex == 0 &&
		FirstNone == 0 &&
		MissingIndex < 0 &&
		CaseIndex == 0 &&
		AuthoredIndex == 0;
}
/** @end */

/**
 * @begin get-display-name-text-by-index
 * @summary missing name is the diagnostic path.
 * @topic Deferred
 */
// Inputs: UEnum for EAttachmentRule

bool ObserveGetDisplayNameTextByIndexNominal()
{
	UEnum EnumObject = Cast<UEnum>(FindObject("/Script/Engine.EAttachmentRule"));
	if (EnumObject == nullptr)
	{
		throw("TS_UEnum_IndexAndIteration_01 setup: required EAttachmentRule UEnum is null");
	}
	FText First = EnumObject.GetDisplayNameTextByIndex(0);
	FText Last = EnumObject.GetDisplayNameTextByIndex(EnumObject.NumEnums() - 1);
	FString FirstString = First.ToString();
	FString LastString = Last.ToString();
	return FirstString.Len() > 0 && LastString.Len() > 0;
}
/** @end */

/**
 * @begin egetbynameflags-none-matches-getindexbyname
 * @summary EGetByNameFlags::None matches default GetIndexByName omission at index 0.
 * @topic Deferred
 */
bool ObserveSurface003Nominal()
{
	EGetByNameFlags None = EGetByNameFlags::None;
	UEnum EnumObject = Cast<UEnum>(FindObject("/Script/Engine.EAttachmentRule"));
	if (EnumObject == nullptr)
	{
		throw("TS_UEnum_NamespaceAndGlobalFunctions_01 setup: required EAttachmentRule UEnum is null");
	}
	FName FirstName = EnumObject.GetNameByIndex(0);
	int32 DefaultIndex = EnumObject.GetIndexByName(FirstName);
	int32 NoneIndex = EnumObject.GetIndexByName(FirstName, None);
	return None == EGetByNameFlags::None && DefaultIndex == 0 && NoneIndex == 0;
}
/** @end */

/**
 * @begin egetbynameflags-errorifnotfound-still-finds
 * @summary EGetByNameFlags::ErrorIfNotFound still finds a present enumerator at index 0.
 * @topic Deferred
 */
bool ObserveSurface004Nominal()
{
	EGetByNameFlags ErrorIfNotFound = EGetByNameFlags::ErrorIfNotFound;
	UEnum EnumObject = Cast<UEnum>(FindObject("/Script/Engine.EAttachmentRule"));
	if (EnumObject == nullptr)
	{
		throw("TS_UEnum_NamespaceAndGlobalFunctions_01 setup: required EAttachmentRule UEnum is null");
	}
	FName FirstName = EnumObject.GetNameByIndex(0);
	int32 FoundIndex = EnumObject.GetIndexByName(FirstName, ErrorIfNotFound);
	return ErrorIfNotFound == EGetByNameFlags::ErrorIfNotFound && FoundIndex == 0;
}
/** @end */

/**
 * @begin egetbynameflags-casesensitive-finds-first
 * @summary EGetByNameFlags::CaseSensitive finds the first enumerator at index 0.
 * @topic Deferred
 */
bool ObserveSurface005Nominal()
{
	EGetByNameFlags CaseSensitive = EGetByNameFlags::CaseSensitive;
	UEnum EnumObject = Cast<UEnum>(FindObject("/Script/Engine.EAttachmentRule"));
	if (EnumObject == nullptr)
	{
		throw("TS_UEnum_NamespaceAndGlobalFunctions_01 setup: required EAttachmentRule UEnum is null");
	}
	FName FirstName = EnumObject.GetNameByIndex(0);
	int32 FoundIndex = EnumObject.GetIndexByName(FirstName, CaseSensitive);
	return CaseSensitive == EGetByNameFlags::CaseSensitive && FoundIndex == 0;
}
/** @end */

/**
 * @begin egetbynameflags-checkauthoredname-finds-index
 * @summary EGetByNameFlags::CheckAuthoredName finds index 0 by name and by name string.
 * @topic Deferred
 */
bool ObserveSurface006Nominal()
{
	EGetByNameFlags CheckAuthoredName = EGetByNameFlags::CheckAuthoredName;
	UEnum EnumObject = Cast<UEnum>(FindObject("/Script/Engine.EAttachmentRule"));
	if (EnumObject == nullptr)
	{
		throw("TS_UEnum_NamespaceAndGlobalFunctions_01 setup: required EAttachmentRule UEnum is null");
	}
	FName FirstName = EnumObject.GetNameByIndex(0);
	int32 FoundIndex = EnumObject.GetIndexByName(FirstName, CheckAuthoredName);
	FString FirstString = EnumObject.GetNameStringByIndex(0);
	int32 AuthoredStringIndex = EnumObject.GetIndexByNameString(FirstString, CheckAuthoredName);
	return CheckAuthoredName == EGetByNameFlags::CheckAuthoredName &&
		FoundIndex == 0 &&
		AuthoredStringIndex == 0;
}
/** @end */

/**
 * @begin get-name-by-value
 * @summary the UEnum object.
 * @topic Deferred
 */
bool ObserveGetNameByValueNominal()
{
	UEnum EnumObject = Cast<UEnum>(FindObject("/Script/Engine.EAttachmentRule"));
	if (EnumObject == nullptr)
	{
		throw("TS_UEnum_Queries_01 setup: required EAttachmentRule UEnum is null");
	}
	int64 FirstValue = EnumObject.GetValueByName(EnumObject.GetNameByIndex(0));
	FName FirstName = EnumObject.GetNameByValue(FirstValue);
	FName MissingName = EnumObject.GetNameByValue(9999);
	return !FirstName.IsNone() && MissingName.IsNone();
}
/** @end */

/**
 * @begin get-value-by-name
 * @summary the UEnum object.
 * @topic Deferred
 */
bool ObserveGetValueByNameNominal()
{
	UEnum EnumObject = Cast<UEnum>(FindObject("/Script/Engine.EAttachmentRule"));
	if (EnumObject == nullptr)
	{
		throw("TS_UEnum_Queries_01 setup: required EAttachmentRule UEnum is null");
	}
	FName FirstName = EnumObject.GetNameByIndex(0);
	int64 FirstValue = EnumObject.GetValueByName(FirstName);
	int64 FirstNone = EnumObject.GetValueByName(FirstName, EGetByNameFlags::None);
	int64 MissingValue = EnumObject.GetValueByName(FName("DefinitelyMissing"));
	int64 CaseValue = EnumObject.GetValueByName(FirstName, EGetByNameFlags::CaseSensitive);
	return FirstValue == FirstNone &&
		FirstValue >= 0 &&
		MissingValue != FirstValue &&
		CaseValue == FirstValue;
}
/** @end */

/**
 * @begin get-name-string-by-value
 * @summary the UEnum object.
 * @topic Deferred
 */
bool ObserveGetNameStringByValueNominal()
{
	UEnum EnumObject = Cast<UEnum>(FindObject("/Script/Engine.EAttachmentRule"));
	if (EnumObject == nullptr)
	{
		throw("TS_UEnum_Queries_01 setup: required EAttachmentRule UEnum is null");
	}
	int64 FirstValue = EnumObject.GetValueByName(EnumObject.GetNameByIndex(0));
	FString First = EnumObject.GetNameStringByValue(FirstValue);
	FString Missing = EnumObject.GetNameStringByValue(9999);
	return First.Len() > 0 && Missing.IsEmpty();
}
/** @end */

/**
 * @begin get-value-by-name-string
 * @summary the UEnum object.
 * @topic Deferred
 */
bool ObserveGetValueByNameStringNominal()
{
	UEnum EnumObject = Cast<UEnum>(FindObject("/Script/Engine.EAttachmentRule"));
	if (EnumObject == nullptr)
	{
		throw("TS_UEnum_Queries_01 setup: required EAttachmentRule UEnum is null");
	}
	FString FirstString = EnumObject.GetNameStringByIndex(0);
	int64 FirstValue = EnumObject.GetValueByNameString(FirstString);
	int64 FirstNone = EnumObject.GetValueByNameString(FirstString, EGetByNameFlags::None);
	int64 MissingValue = EnumObject.GetValueByNameString("DefinitelyMissing");
	int64 CaseValue = EnumObject.GetValueByNameString(FirstString, EGetByNameFlags::CaseSensitive);
	return FirstValue == FirstNone &&
		FirstValue >= 0 &&
		MissingValue != FirstValue &&
		CaseValue == FirstValue;
}
/** @end */

/**
 * @begin get-display-name-text-by-value
 * @summary the UEnum object.
 * @topic Deferred
 */
bool ObserveGetDisplayNameTextByValueNominal()
{
	UEnum EnumObject = Cast<UEnum>(FindObject("/Script/Engine.EAttachmentRule"));
	if (EnumObject == nullptr)
	{
		throw("TS_UEnum_Queries_01 setup: required EAttachmentRule UEnum is null");
	}
	int64 FirstValue = EnumObject.GetValueByName(EnumObject.GetNameByIndex(0));
	FText First = EnumObject.GetDisplayNameTextByValue(FirstValue);
	FString FirstString = First.ToString();
	return FirstString.Len() > 0;
}
/** @end */

/**
 * @begin get-max-enum-value
 * @summary the UEnum object.
 * @topic Deferred
 */
bool ObserveGetMaxEnumValueNominal()
{
	UEnum EnumObject = Cast<UEnum>(FindObject("/Script/Engine.EAttachmentRule"));
	if (EnumObject == nullptr)
	{
		throw("TS_UEnum_Queries_01 setup: required EAttachmentRule UEnum is null");
	}
	int64 MaxValue = EnumObject.GetMaxEnumValue();
	int64 FirstValue = EnumObject.GetValueByName(EnumObject.GetNameByIndex(0));
	return MaxValue >= FirstValue;
}
/** @end */

/**
 * @begin num-enums
 * @summary the UEnum object.
 * @topic Deferred
 */
bool ObserveNumEnumsNominal()
{
	UEnum EnumObject = Cast<UEnum>(FindObject("/Script/Engine.EAttachmentRule"));
	if (EnumObject == nullptr)
	{
		throw("TS_UEnum_Queries_01 setup: required EAttachmentRule UEnum is null");
	}
	return EnumObject.NumEnums() > 0;
}
/** @end */

/**
 * @begin is-valid-enum-value
 * @summary the UEnum object.
 * @topic Deferred
 */
bool ObserveIsValidEnumValueNominal()
{
	UEnum EnumObject = Cast<UEnum>(FindObject("/Script/Engine.EAttachmentRule"));
	if (EnumObject == nullptr)
	{
		throw("TS_UEnum_Queries_01 setup: required EAttachmentRule UEnum is null");
	}
	int64 FirstValue = EnumObject.GetValueByName(EnumObject.GetNameByIndex(0));
	return EnumObject.IsValidEnumValue(FirstValue) && !EnumObject.IsValidEnumValue(9999);
}
/** @end */

/**
 * @begin is-valid-enum-name
 * @summary the UEnum object.
 * @topic Deferred
 */
bool ObserveIsValidEnumNameNominal()
{
	UEnum EnumObject = Cast<UEnum>(FindObject("/Script/Engine.EAttachmentRule"));
	if (EnumObject == nullptr)
	{
		throw("TS_UEnum_Queries_01 setup: required EAttachmentRule UEnum is null");
	}
	FName FirstName = EnumObject.GetNameByIndex(0);
	return EnumObject.IsValidEnumName(FirstName) &&
		!EnumObject.IsValidEnumName(FName("DefinitelyMissing")) &&
		!EnumObject.IsValidEnumName(NAME_None);
}
/** @end */

/**
 * @begin contains-existing-max
 * @summary the UEnum object.
 * @topic Deferred
 */
bool ObserveContainsExistingMaxNominal()
{
	UEnum EnumObject = Cast<UEnum>(FindObject("/Script/Engine.EAttachmentRule"));
	if (EnumObject == nullptr)
	{
		throw("TS_UEnum_Queries_01 setup: required EAttachmentRule UEnum is null");
	}
	return !EnumObject.ContainsExistingMax();
}
/** @end */
