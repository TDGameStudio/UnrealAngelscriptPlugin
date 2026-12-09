/**
 * @summary Pure value TSet Add, duplicate rejection, and Append tests.
 * @topic Containers, TSet, GameHost, Positive, JIT, Add, IsolatedEngine
 */

/**
 * @begin AddAndContains
 * @summary Add inserts unique int members verified by Contains.
 */
bool AddAndContains()
{
	TSet<int> Values;
	Values.Add(10);
	return Values.Num() == 1 && Values.Contains(10);
}

bool Verify_AddAndContains()
{
	if (!AddAndContains()) return false;
	return true;
}
/** @end */

/**
 * @begin AddElementIsContained
 * @summary Add inserts distinct elements across pure value types.
 */
bool AddElementIsContained()
{
	TSet<int32> Values;
	Values.Add(1);
	Values.Add(2);
	return Values.Num() == 2 && Values.Contains(1) && Values.Contains(2);
}

bool AddElementIsContainedBool()
{
	TSet<bool> Values;
	Values.Add(true);
	Values.Add(false);
	return Values.Num() == 2 && Values.Contains(true) && Values.Contains(false);
}

bool AddElementIsContainedFName()
{
	TSet<FName> Values;
	Values.Add(FName("Red"));
	Values.Add(FName("Green"));
	return Values.Num() == 2 && Values.Contains(FName("Red")) && Values.Contains(FName("Green"));
}

bool AddElementIsContainedFString()
{
	TSet<FString> Values;
	Values.Add("alpha");
	Values.Add("beta");
	return Values.Num() == 2 && Values.Contains("alpha") && Values.Contains("beta");
}

bool AddElementIsContainedFVector()
{
	TSet<FVector> Values;
	Values.Add(FVector(1.0f, 0.0f, 0.0f));
	Values.Add(FVector(0.0f, 1.0f, 0.0f));
	return Values.Num() == 2
		&& Values.Contains(FVector(1.0f, 0.0f, 0.0f))
		&& Values.Contains(FVector(0.0f, 1.0f, 0.0f));
}

void FillByAddElementIsContained(TSet<int32>& Result)
{
	Result.Add(10);
	Result.Add(20);
	Result.Add(30);
}

void FillByAddElementIsContainedBool(TSet<bool>& Result)
{
	Result.Add(true);
	Result.Add(false);
}

void FillByAddElementIsContainedFName(TSet<FName>& Result)
{
	Result.Add(FName("Red"));
	Result.Add(FName("Green"));
	Result.Add(FName("Blue"));
}

void FillByAddElementIsContainedFString(TSet<FString>& Result)
{
	Result.Add("alpha");
	Result.Add("beta");
	Result.Add("gamma");
}

void FillByAddElementIsContainedFVector(TSet<FVector>& Result)
{
	Result.Add(FVector(1.0f, 0.0f, 0.0f));
	Result.Add(FVector(0.0f, 1.0f, 0.0f));
	Result.Add(FVector(0.0f, 0.0f, 1.0f));
}

void MutateAddElementIsContained(TSet<int32>& Values)
{
	Values.Add(30);
}

void MutateAddElementIsContainedBool(TSet<bool>& Values)
{
	Values.Add(false);
}

void MutateAddElementIsContainedFName(TSet<FName>& Values)
{
	Values.Add(FName("Blue"));
}

void MutateAddElementIsContainedFString(TSet<FString>& Values)
{
	Values.Add("gamma");
}

void MutateAddElementIsContainedFVector(TSet<FVector>& Values)
{
	Values.Add(FVector(0.0f, 0.0f, 1.0f));
}

bool ReadAddElementIsContained(const TSet<int32>& Values)
{
	return Values.Num() == 3 && Values.Contains(10) && Values.Contains(20) && Values.Contains(30);
}

bool ReadAddElementIsContainedBool(const TSet<bool>& Values)
{
	return Values.Num() == 2 && Values.Contains(true) && Values.Contains(false);
}

bool ReadAddElementIsContainedFName(const TSet<FName>& Values)
{
	return Values.Num() == 3 && Values.Contains(FName("Red")) && Values.Contains(FName("Green")) && Values.Contains(FName("Blue"));
}

bool ReadAddElementIsContainedFString(const TSet<FString>& Values)
{
	return Values.Num() == 3 && Values.Contains("alpha") && Values.Contains("beta") && Values.Contains("gamma");
}

bool ReadAddElementIsContainedFVector(const TSet<FVector>& Values)
{
	return Values.Num() == 3
		&& Values.Contains(FVector(1.0f, 0.0f, 0.0f))
		&& Values.Contains(FVector(0.0f, 1.0f, 0.0f))
		&& Values.Contains(FVector(0.0f, 0.0f, 1.0f));
}

bool Verify_AddElementIsContained()
{
	if (!AddElementIsContained()) return false;
	if (!AddElementIsContainedBool()) return false;
	if (!AddElementIsContainedFName()) return false;
	if (!AddElementIsContainedFString()) return false;
	if (!AddElementIsContainedFVector()) return false;
	TSet<int32> Set_AddElementIsContained;
	FillByAddElementIsContained(Set_AddElementIsContained);
	if (!ReadAddElementIsContained(Set_AddElementIsContained)) return false;
	MutateAddElementIsContained(Set_AddElementIsContained);
	TSet<bool> Set_AddElementIsContainedBool;
	FillByAddElementIsContainedBool(Set_AddElementIsContainedBool);
	if (!ReadAddElementIsContainedBool(Set_AddElementIsContainedBool)) return false;
	MutateAddElementIsContainedBool(Set_AddElementIsContainedBool);
	TSet<FName> Set_AddElementIsContainedFName;
	FillByAddElementIsContainedFName(Set_AddElementIsContainedFName);
	if (!ReadAddElementIsContainedFName(Set_AddElementIsContainedFName)) return false;
	MutateAddElementIsContainedFName(Set_AddElementIsContainedFName);
	TSet<FString> Set_AddElementIsContainedFString;
	FillByAddElementIsContainedFString(Set_AddElementIsContainedFString);
	if (!ReadAddElementIsContainedFString(Set_AddElementIsContainedFString)) return false;
	MutateAddElementIsContainedFString(Set_AddElementIsContainedFString);
	TSet<FVector> Set_AddElementIsContainedFVector;
	FillByAddElementIsContainedFVector(Set_AddElementIsContainedFVector);
	if (!ReadAddElementIsContainedFVector(Set_AddElementIsContainedFVector)) return false;
	MutateAddElementIsContainedFVector(Set_AddElementIsContainedFVector);
	return true;
}
/** @end */

/**
 * @begin AddDuplicateIgnored
 * @summary Add ignores duplicate elements without growing Num across pure value types.
 */
bool AddDuplicateIgnored()
{
	TSet<int> Values;
	Values.Add(10);
	if (Values.Num() != 1 || !Values.Contains(10))
	{
		return false;
	}

	Values.Add(10);
	return Values.Num() == 1 && Values.Contains(10);
}

bool AddDuplicateIgnoredBool()
{
	TSet<bool> Values;
	Values.Add(true);
	if (Values.Num() != 1 || !Values.Contains(true))
	{
		return false;
	}

	Values.Add(true);
	return Values.Num() == 1 && Values.Contains(true);
}

bool AddDuplicateIgnoredFName()
{
	TSet<FName> Values;
	Values.Add(FName("Red"));
	if (Values.Num() != 1 || !Values.Contains(FName("Red")))
	{
		return false;
	}

	Values.Add(FName("Red"));
	return Values.Num() == 1 && Values.Contains(FName("Red"));
}

bool AddDuplicateIgnoredFString()
{
	TSet<FString> Values;
	Values.Add("alpha");
	if (Values.Num() != 1 || !Values.Contains("alpha"))
	{
		return false;
	}

	Values.Add("alpha");
	return Values.Num() == 1 && Values.Contains("alpha");
}

bool AddDuplicateIgnoredFVector()
{
	TSet<FVector> Values;
	Values.Add(FVector(1.0f, 0.0f, 0.0f));
	if (Values.Num() != 1 || !Values.Contains(FVector(1.0f, 0.0f, 0.0f)))
	{
		return false;
	}

	Values.Add(FVector(1.0f, 0.0f, 0.0f));
	return Values.Num() == 1 && Values.Contains(FVector(1.0f, 0.0f, 0.0f));
}

void FillByAddDuplicateIgnored(TSet<int32>& Result)
{
	Result.Add(10);
	Result.Add(10);
}

void FillByAddDuplicateIgnoredBool(TSet<bool>& Result)
{
	Result.Add(true);
	Result.Add(true);
}

void FillByAddDuplicateIgnoredFName(TSet<FName>& Result)
{
	Result.Add(FName("Red"));
	Result.Add(FName("Red"));
}

void FillByAddDuplicateIgnoredFString(TSet<FString>& Result)
{
	Result.Add("alpha");
	Result.Add("alpha");
}

void FillByAddDuplicateIgnoredFVector(TSet<FVector>& Result)
{
	Result.Add(FVector(1.0f, 0.0f, 0.0f));
	Result.Add(FVector(1.0f, 0.0f, 0.0f));
}

void MutateAddDuplicateIgnored(TSet<int32>& Values)
{
	Values.Add(10);
}

void MutateAddDuplicateIgnoredBool(TSet<bool>& Values)
{
	Values.Add(true);
}

void MutateAddDuplicateIgnoredFName(TSet<FName>& Values)
{
	Values.Add(FName("Red"));
}

void MutateAddDuplicateIgnoredFString(TSet<FString>& Values)
{
	Values.Add("alpha");
}

void MutateAddDuplicateIgnoredFVector(TSet<FVector>& Values)
{
	Values.Add(FVector(1.0f, 0.0f, 0.0f));
}

bool ReadAddDuplicateIgnored(const TSet<int32>& Values)
{
	return Values.Num() == 1 && Values.Contains(10);
}

bool ReadAddDuplicateIgnoredBool(const TSet<bool>& Values)
{
	return Values.Num() == 1 && Values.Contains(true);
}

bool ReadAddDuplicateIgnoredFName(const TSet<FName>& Values)
{
	return Values.Num() == 1 && Values.Contains(FName("Red"));
}

bool ReadAddDuplicateIgnoredFString(const TSet<FString>& Values)
{
	return Values.Num() == 1 && Values.Contains("alpha");
}

bool ReadAddDuplicateIgnoredFVector(const TSet<FVector>& Values)
{
	return Values.Num() == 1 && Values.Contains(FVector(1.0f, 0.0f, 0.0f));
}

bool Verify_AddDuplicateIgnored()
{
	if (!AddDuplicateIgnored()) return false;
	if (!AddDuplicateIgnoredBool()) return false;
	if (!AddDuplicateIgnoredFName()) return false;
	if (!AddDuplicateIgnoredFString()) return false;
	if (!AddDuplicateIgnoredFVector()) return false;
	TSet<int32> Set_AddDuplicateIgnored;
	FillByAddDuplicateIgnored(Set_AddDuplicateIgnored);
	if (!ReadAddDuplicateIgnored(Set_AddDuplicateIgnored)) return false;
	MutateAddDuplicateIgnored(Set_AddDuplicateIgnored);
	TSet<bool> Set_AddDuplicateIgnoredBool;
	FillByAddDuplicateIgnoredBool(Set_AddDuplicateIgnoredBool);
	if (!ReadAddDuplicateIgnoredBool(Set_AddDuplicateIgnoredBool)) return false;
	MutateAddDuplicateIgnoredBool(Set_AddDuplicateIgnoredBool);
	TSet<FName> Set_AddDuplicateIgnoredFName;
	FillByAddDuplicateIgnoredFName(Set_AddDuplicateIgnoredFName);
	if (!ReadAddDuplicateIgnoredFName(Set_AddDuplicateIgnoredFName)) return false;
	MutateAddDuplicateIgnoredFName(Set_AddDuplicateIgnoredFName);
	TSet<FString> Set_AddDuplicateIgnoredFString;
	FillByAddDuplicateIgnoredFString(Set_AddDuplicateIgnoredFString);
	if (!ReadAddDuplicateIgnoredFString(Set_AddDuplicateIgnoredFString)) return false;
	MutateAddDuplicateIgnoredFString(Set_AddDuplicateIgnoredFString);
	TSet<FVector> Set_AddDuplicateIgnoredFVector;
	FillByAddDuplicateIgnoredFVector(Set_AddDuplicateIgnoredFVector);
	if (!ReadAddDuplicateIgnoredFVector(Set_AddDuplicateIgnoredFVector)) return false;
	MutateAddDuplicateIgnoredFVector(Set_AddDuplicateIgnoredFVector);
	return true;
}
/** @end */

/**
 * @begin AppendOtherSet
 * @summary Append merges elements from another set across pure value types.
 */
bool AppendOtherSet()
{
	TSet<int32> Values;
	Values.Add(1);
	TSet<int32> Other;
	Other.Add(3);
	Other.Add(4);
	Values.Append(Other);
	return Values.Num() == 3
		&& Values.Contains(1)
		&& Values.Contains(3)
		&& Values.Contains(4)
		&& Other.Num() == 2;
}

bool AppendOtherSetBool()
{
	TSet<bool> Values;
	Values.Add(true);
	TSet<bool> Other;
	Other.Add(false);
	Values.Append(Other);
	return Values.Num() == 2
		&& Values.Contains(true)
		&& Values.Contains(false)
		&& Other.Num() == 1;
}

bool AppendOtherSetFName()
{
	TSet<FName> Values;
	Values.Add(FName("Red"));
	TSet<FName> Other;
	Other.Add(FName("Blue"));
	Other.Add(FName("Yellow"));
	Values.Append(Other);
	return Values.Num() == 3
		&& Values.Contains(FName("Red"))
		&& Values.Contains(FName("Blue"))
		&& Values.Contains(FName("Yellow"))
		&& Other.Num() == 2;
}

bool AppendOtherSetFString()
{
	TSet<FString> Values;
	Values.Add("alpha");
	TSet<FString> Other;
	Other.Add("gamma");
	Other.Add("delta");
	Values.Append(Other);
	return Values.Num() == 3
		&& Values.Contains("alpha")
		&& Values.Contains("gamma")
		&& Values.Contains("delta")
		&& Other.Num() == 2;
}

bool AppendOtherSetFVector()
{
	TSet<FVector> Values;
	Values.Add(FVector(1.0f, 0.0f, 0.0f));
	TSet<FVector> Other;
	Other.Add(FVector(0.0f, 0.0f, 1.0f));
	Other.Add(FVector(1.0f, 1.0f, 0.0f));
	Values.Append(Other);
	return Values.Num() == 3
		&& Values.Contains(FVector(1.0f, 0.0f, 0.0f))
		&& Values.Contains(FVector(0.0f, 0.0f, 1.0f))
		&& Values.Contains(FVector(1.0f, 1.0f, 0.0f))
		&& Other.Num() == 2;
}

void FillByAppendOtherSet(TSet<int32>& Result)
{
	Result.Add(1);
	TSet<int32> Other;
	Other.Add(3);
	Other.Add(4);
	Result.Append(Other);
}

void FillByAppendOtherSetBool(TSet<bool>& Result)
{
	Result.Add(true);
	TSet<bool> Other;
	Other.Add(false);
	Result.Append(Other);
}

void FillByAppendOtherSetFName(TSet<FName>& Result)
{
	Result.Add(FName("Red"));
	TSet<FName> Other;
	Other.Add(FName("Blue"));
	Other.Add(FName("Yellow"));
	Result.Append(Other);
}

void FillByAppendOtherSetFString(TSet<FString>& Result)
{
	Result.Add("alpha");
	TSet<FString> Other;
	Other.Add("gamma");
	Other.Add("delta");
	Result.Append(Other);
}

void FillByAppendOtherSetFVector(TSet<FVector>& Result)
{
	Result.Add(FVector(1.0f, 0.0f, 0.0f));
	TSet<FVector> Other;
	Other.Add(FVector(0.0f, 0.0f, 1.0f));
	Other.Add(FVector(1.0f, 1.0f, 0.0f));
	Result.Append(Other);
}

void MutateAppendOtherSet(TSet<int32>& Values)
{
	TSet<int32> Other;
	Other.Add(3);
	Other.Add(4);
	Values.Append(Other);
}

void MutateAppendOtherSetBool(TSet<bool>& Values)
{
	TSet<bool> Other;
	Other.Add(false);
	Values.Append(Other);
}

void MutateAppendOtherSetFName(TSet<FName>& Values)
{
	TSet<FName> Other;
	Other.Add(FName("Blue"));
	Other.Add(FName("Yellow"));
	Values.Append(Other);
}

void MutateAppendOtherSetFString(TSet<FString>& Values)
{
	TSet<FString> Other;
	Other.Add("gamma");
	Other.Add("delta");
	Values.Append(Other);
}

void MutateAppendOtherSetFVector(TSet<FVector>& Values)
{
	TSet<FVector> Other;
	Other.Add(FVector(0.0f, 0.0f, 1.0f));
	Other.Add(FVector(1.0f, 1.0f, 0.0f));
	Values.Append(Other);
}

bool ReadAppendOtherSet(const TSet<int32>& Values)
{
	return Values.Num() == 3 && Values.Contains(1) && Values.Contains(3) && Values.Contains(4);
}

bool ReadAppendOtherSetBool(const TSet<bool>& Values)
{
	return Values.Num() == 2 && Values.Contains(true) && Values.Contains(false);
}

bool ReadAppendOtherSetFName(const TSet<FName>& Values)
{
	return Values.Num() == 3 && Values.Contains(FName("Red")) && Values.Contains(FName("Blue")) && Values.Contains(FName("Yellow"));
}

bool ReadAppendOtherSetFString(const TSet<FString>& Values)
{
	return Values.Num() == 3 && Values.Contains("alpha") && Values.Contains("gamma") && Values.Contains("delta");
}

bool ReadAppendOtherSetFVector(const TSet<FVector>& Values)
{
	return Values.Num() == 3
		&& Values.Contains(FVector(1.0f, 0.0f, 0.0f))
		&& Values.Contains(FVector(0.0f, 0.0f, 1.0f))
		&& Values.Contains(FVector(1.0f, 1.0f, 0.0f));
}

bool Verify_AppendOtherSet()
{
	if (!AppendOtherSet()) return false;
	if (!AppendOtherSetBool()) return false;
	if (!AppendOtherSetFName()) return false;
	if (!AppendOtherSetFString()) return false;
	if (!AppendOtherSetFVector()) return false;
	TSet<int32> Set_AppendOtherSet;
	FillByAppendOtherSet(Set_AppendOtherSet);
	if (!ReadAppendOtherSet(Set_AppendOtherSet)) return false;
	MutateAppendOtherSet(Set_AppendOtherSet);
	TSet<bool> Set_AppendOtherSetBool;
	FillByAppendOtherSetBool(Set_AppendOtherSetBool);
	if (!ReadAppendOtherSetBool(Set_AppendOtherSetBool)) return false;
	MutateAppendOtherSetBool(Set_AppendOtherSetBool);
	TSet<FName> Set_AppendOtherSetFName;
	FillByAppendOtherSetFName(Set_AppendOtherSetFName);
	if (!ReadAppendOtherSetFName(Set_AppendOtherSetFName)) return false;
	MutateAppendOtherSetFName(Set_AppendOtherSetFName);
	TSet<FString> Set_AppendOtherSetFString;
	FillByAppendOtherSetFString(Set_AppendOtherSetFString);
	if (!ReadAppendOtherSetFString(Set_AppendOtherSetFString)) return false;
	MutateAppendOtherSetFString(Set_AppendOtherSetFString);
	TSet<FVector> Set_AppendOtherSetFVector;
	FillByAppendOtherSetFVector(Set_AppendOtherSetFVector);
	if (!ReadAppendOtherSetFVector(Set_AppendOtherSetFVector)) return false;
	MutateAppendOtherSetFVector(Set_AppendOtherSetFVector);
	return true;
}
/** @end */
