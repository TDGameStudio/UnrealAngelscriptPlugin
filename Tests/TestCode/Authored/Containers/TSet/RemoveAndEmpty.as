/**
 * @summary Pure value TSet Remove, Empty, and Reset tests.
 * @topic Containers, TSet, GameHost, Positive, JIT, RemoveAndEmpty, IsolatedEngine
 */

/**
 * @begin RemoveElementDropsMember
 * @summary Remove deletes existing members and updates Num across pure value types.
 */
void FillByRemoveElementDropsMember(TSet<int32>& Result)
{
	Result.Add(1);
	Result.Add(2);
	Result.Remove(1);
}

void FillByRemoveElementDropsMemberBool(TSet<bool>& Result)
{
	Result.Add(true);
	Result.Add(false);
	Result.Remove(true);
}

void FillByRemoveElementDropsMemberFName(TSet<FName>& Result)
{
	Result.Add(FName("Red"));
	Result.Add(FName("Green"));
	Result.Remove(FName("Red"));
}

void FillByRemoveElementDropsMemberFString(TSet<FString>& Result)
{
	Result.Add("alpha");
	Result.Add("beta");
	Result.Remove("alpha");
}

void FillByRemoveElementDropsMemberFVector(TSet<FVector>& Result)
{
	Result.Add(FVector(1.0f, 0.0f, 0.0f));
	Result.Add(FVector(0.0f, 1.0f, 0.0f));
	Result.Remove(FVector(1.0f, 0.0f, 0.0f));
}

void MutateRemoveElementDropsMember(TSet<int32>& Values)
{
	Values.Remove(1);
}

void MutateRemoveElementDropsMemberBool(TSet<bool>& Values)
{
	Values.Remove(true);
}

void MutateRemoveElementDropsMemberFName(TSet<FName>& Values)
{
	Values.Remove(FName("Red"));
}

void MutateRemoveElementDropsMemberFString(TSet<FString>& Values)
{
	Values.Remove("alpha");
}

void MutateRemoveElementDropsMemberFVector(TSet<FVector>& Values)
{
	Values.Remove(FVector(1.0f, 0.0f, 0.0f));
}

bool ReadRemoveElementDropsMember(const TSet<int32>& Values)
{
	return Values.Num() == 1 && Values.Contains(2) && !Values.Contains(1);
}

bool ReadRemoveElementDropsMemberBool(const TSet<bool>& Values)
{
	return Values.Num() == 1 && Values.Contains(false) && !Values.Contains(true);
}

bool ReadRemoveElementDropsMemberFName(const TSet<FName>& Values)
{
	return Values.Num() == 1 && Values.Contains(FName("Green")) && !Values.Contains(FName("Red"));
}

bool ReadRemoveElementDropsMemberFString(const TSet<FString>& Values)
{
	return Values.Num() == 1 && Values.Contains("beta") && !Values.Contains("alpha");
}

bool ReadRemoveElementDropsMemberFVector(const TSet<FVector>& Values)
{
	return Values.Num() == 1
		&& Values.Contains(FVector(0.0f, 1.0f, 0.0f))
		&& !Values.Contains(FVector(1.0f, 0.0f, 0.0f));
}

bool RemoveElementDropsMember()
{
	TSet<int32> Values;
	Values.Add(1);
	Values.Add(2);
	bool bRemoved = Values.Remove(1);
	return bRemoved && Values.Num() == 1 && Values.Contains(2) && !Values.Contains(1);
}

bool RemoveElementDropsMemberBool()
{
	TSet<bool> Values;
	Values.Add(true);
	Values.Add(false);
	bool bRemoved = Values.Remove(true);
	return bRemoved && Values.Num() == 1 && Values.Contains(false) && !Values.Contains(true);
}

bool RemoveElementDropsMemberFName()
{
	TSet<FName> Values;
	Values.Add(FName("Red"));
	Values.Add(FName("Green"));
	bool bRemoved = Values.Remove(FName("Red"));
	return bRemoved && Values.Num() == 1 && Values.Contains(FName("Green")) && !Values.Contains(FName("Red"));
}

bool RemoveElementDropsMemberFString()
{
	TSet<FString> Values;
	Values.Add("alpha");
	Values.Add("beta");
	bool bRemoved = Values.Remove("alpha");
	return bRemoved && Values.Num() == 1 && Values.Contains("beta") && !Values.Contains("alpha");
}

bool RemoveElementDropsMemberFVector()
{
	TSet<FVector> Values;
	Values.Add(FVector(1.0f, 0.0f, 0.0f));
	Values.Add(FVector(0.0f, 1.0f, 0.0f));
	bool bRemoved = Values.Remove(FVector(1.0f, 0.0f, 0.0f));
	return bRemoved
		&& Values.Num() == 1
		&& Values.Contains(FVector(0.0f, 1.0f, 0.0f))
		&& !Values.Contains(FVector(1.0f, 0.0f, 0.0f));
}

bool Verify_RemoveElementDropsMember()
{
	if (!RemoveElementDropsMember()) return false;
	if (!RemoveElementDropsMemberBool()) return false;
	if (!RemoveElementDropsMemberFName()) return false;
	if (!RemoveElementDropsMemberFString()) return false;
	if (!RemoveElementDropsMemberFVector()) return false;
	TSet<int32> Set_RemoveElementDropsMember;
	FillByRemoveElementDropsMember(Set_RemoveElementDropsMember);
	if (!ReadRemoveElementDropsMember(Set_RemoveElementDropsMember)) return false;
	MutateRemoveElementDropsMember(Set_RemoveElementDropsMember);
	TSet<bool> Set_RemoveElementDropsMemberBool;
	FillByRemoveElementDropsMemberBool(Set_RemoveElementDropsMemberBool);
	if (!ReadRemoveElementDropsMemberBool(Set_RemoveElementDropsMemberBool)) return false;
	MutateRemoveElementDropsMemberBool(Set_RemoveElementDropsMemberBool);
	TSet<FName> Set_RemoveElementDropsMemberFName;
	FillByRemoveElementDropsMemberFName(Set_RemoveElementDropsMemberFName);
	if (!ReadRemoveElementDropsMemberFName(Set_RemoveElementDropsMemberFName)) return false;
	MutateRemoveElementDropsMemberFName(Set_RemoveElementDropsMemberFName);
	TSet<FString> Set_RemoveElementDropsMemberFString;
	FillByRemoveElementDropsMemberFString(Set_RemoveElementDropsMemberFString);
	if (!ReadRemoveElementDropsMemberFString(Set_RemoveElementDropsMemberFString)) return false;
	MutateRemoveElementDropsMemberFString(Set_RemoveElementDropsMemberFString);
	TSet<FVector> Set_RemoveElementDropsMemberFVector;
	FillByRemoveElementDropsMemberFVector(Set_RemoveElementDropsMemberFVector);
	if (!ReadRemoveElementDropsMemberFVector(Set_RemoveElementDropsMemberFVector)) return false;
	MutateRemoveElementDropsMemberFVector(Set_RemoveElementDropsMemberFVector);
	return true;
}
/** @end */

/**
 * @begin RemoveMissing
 * @summary Remove returns false for absent members without changing Num.
 */
void FillByRemoveMissing(TSet<int32>& Result)
{
	Result.Add(10);
	Result.Remove(99);
}

void FillByRemoveMissingBool(TSet<bool>& Result)
{
	Result.Add(true);
	Result.Remove(false);
}

void FillByRemoveMissingFName(TSet<FName>& Result)
{
	Result.Add(FName("Red"));
	Result.Remove(FName("Missing"));
}

void FillByRemoveMissingFString(TSet<FString>& Result)
{
	Result.Add("alpha");
	Result.Remove("missing");
}

void FillByRemoveMissingFVector(TSet<FVector>& Result)
{
	Result.Add(FVector(1.0f, 0.0f, 0.0f));
	Result.Remove(FVector(9.0f, 9.0f, 9.0f));
}

void MutateRemoveMissing(TSet<int32>& Values)
{
	Values.Remove(99);
}

void MutateRemoveMissingBool(TSet<bool>& Values)
{
	Values.Remove(false);
}

void MutateRemoveMissingFName(TSet<FName>& Values)
{
	Values.Remove(FName("Missing"));
}

void MutateRemoveMissingFString(TSet<FString>& Values)
{
	Values.Remove("missing");
}

void MutateRemoveMissingFVector(TSet<FVector>& Values)
{
	Values.Remove(FVector(9.0f, 9.0f, 9.0f));
}

bool ReadRemoveMissing(const TSet<int32>& Values)
{
	return Values.Num() == 1 && Values.Contains(10);
}

bool ReadRemoveMissingBool(const TSet<bool>& Values)
{
	return Values.Num() == 1 && Values.Contains(true);
}

bool ReadRemoveMissingFName(const TSet<FName>& Values)
{
	return Values.Num() == 1 && Values.Contains(FName("Red"));
}

bool ReadRemoveMissingFString(const TSet<FString>& Values)
{
	return Values.Num() == 1 && Values.Contains("alpha");
}

bool ReadRemoveMissingFVector(const TSet<FVector>& Values)
{
	return Values.Num() == 1 && Values.Contains(FVector(1.0f, 0.0f, 0.0f));
}

bool RemoveMissing()
{
	TSet<int> Values;
	Values.Add(10);
	return !Values.Remove(99) && Values.Num() == 1 && Values.Contains(10);
}

bool RemoveMissingBool()
{
	TSet<bool> Values;
	Values.Add(true);
	return !Values.Remove(false) && Values.Num() == 1 && Values.Contains(true);
}

bool RemoveMissingFName()
{
	TSet<FName> Values;
	Values.Add(FName("Red"));
	return !Values.Remove(FName("Missing")) && Values.Num() == 1 && Values.Contains(FName("Red"));
}

bool RemoveMissingFString()
{
	TSet<FString> Values;
	Values.Add("alpha");
	return !Values.Remove("missing") && Values.Num() == 1 && Values.Contains("alpha");
}

bool RemoveMissingFVector()
{
	TSet<FVector> Values;
	Values.Add(FVector(1.0f, 0.0f, 0.0f));
	return !Values.Remove(FVector(9.0f, 9.0f, 9.0f))
		&& Values.Num() == 1
		&& Values.Contains(FVector(1.0f, 0.0f, 0.0f));
}

bool Verify_RemoveMissing()
{
	if (!RemoveMissing()) return false;
	if (!RemoveMissingBool()) return false;
	if (!RemoveMissingFName()) return false;
	if (!RemoveMissingFString()) return false;
	if (!RemoveMissingFVector()) return false;
	TSet<int32> Set_RemoveMissing;
	FillByRemoveMissing(Set_RemoveMissing);
	if (!ReadRemoveMissing(Set_RemoveMissing)) return false;
	MutateRemoveMissing(Set_RemoveMissing);
	TSet<bool> Set_RemoveMissingBool;
	FillByRemoveMissingBool(Set_RemoveMissingBool);
	if (!ReadRemoveMissingBool(Set_RemoveMissingBool)) return false;
	MutateRemoveMissingBool(Set_RemoveMissingBool);
	TSet<FName> Set_RemoveMissingFName;
	FillByRemoveMissingFName(Set_RemoveMissingFName);
	if (!ReadRemoveMissingFName(Set_RemoveMissingFName)) return false;
	MutateRemoveMissingFName(Set_RemoveMissingFName);
	TSet<FString> Set_RemoveMissingFString;
	FillByRemoveMissingFString(Set_RemoveMissingFString);
	if (!ReadRemoveMissingFString(Set_RemoveMissingFString)) return false;
	MutateRemoveMissingFString(Set_RemoveMissingFString);
	TSet<FVector> Set_RemoveMissingFVector;
	FillByRemoveMissingFVector(Set_RemoveMissingFVector);
	if (!ReadRemoveMissingFVector(Set_RemoveMissingFVector)) return false;
	MutateRemoveMissingFVector(Set_RemoveMissingFVector);
	return true;
}
/** @end */

/**
 * @begin EmptyClearsNum
 * @summary Empty removes all elements from the set across pure value types.
 */
bool EmptyClearsNum()
{
	TSet<int32> Values;
	Values.Add(1);
	Values.Empty();
	return Values.IsEmpty() && Values.Num() == 0;
}

bool EmptyClearsNumBool()
{
	TSet<bool> Values;
	Values.Add(true);
	Values.Empty();
	return Values.IsEmpty() && Values.Num() == 0;
}

bool EmptyClearsNumFName()
{
	TSet<FName> Values;
	Values.Add(FName("Red"));
	Values.Empty();
	return Values.IsEmpty() && Values.Num() == 0;
}

bool EmptyClearsNumFString()
{
	TSet<FString> Values;
	Values.Add("alpha");
	Values.Empty();
	return Values.IsEmpty() && Values.Num() == 0;
}

bool EmptyClearsNumFVector()
{
	TSet<FVector> Values;
	Values.Add(FVector(1.0f, 0.0f, 0.0f));
	Values.Empty();
	return Values.IsEmpty() && Values.Num() == 0;
}

void FillByEmptyClearsNum(TSet<int32>& Result)
{
	Result.Add(1);
	Result.Add(2);
	Result.Empty();
}

void FillByEmptyClearsNumBool(TSet<bool>& Result)
{
	Result.Add(true);
	Result.Add(false);
	Result.Empty();
}

void FillByEmptyClearsNumFName(TSet<FName>& Result)
{
	Result.Add(FName("Red"));
	Result.Add(FName("Green"));
	Result.Empty();
}

void FillByEmptyClearsNumFString(TSet<FString>& Result)
{
	Result.Add("alpha");
	Result.Add("beta");
	Result.Empty();
}

void FillByEmptyClearsNumFVector(TSet<FVector>& Result)
{
	Result.Add(FVector(1.0f, 0.0f, 0.0f));
	Result.Add(FVector(0.0f, 1.0f, 0.0f));
	Result.Empty();
}

void MutateEmptyClearsNum(TSet<int32>& Values)
{
	Values.Empty();
}

void MutateEmptyClearsNumBool(TSet<bool>& Values)
{
	Values.Empty();
}

void MutateEmptyClearsNumFName(TSet<FName>& Values)
{
	Values.Empty();
}

void MutateEmptyClearsNumFString(TSet<FString>& Values)
{
	Values.Empty();
}

void MutateEmptyClearsNumFVector(TSet<FVector>& Values)
{
	Values.Empty();
}

bool ReadEmptyClearsNum(const TSet<int32>& Values)
{
	return Values.IsEmpty() && Values.Num() == 0;
}

bool ReadEmptyClearsNumBool(const TSet<bool>& Values)
{
	return Values.IsEmpty() && Values.Num() == 0;
}

bool ReadEmptyClearsNumFName(const TSet<FName>& Values)
{
	return Values.IsEmpty() && Values.Num() == 0;
}

bool ReadEmptyClearsNumFString(const TSet<FString>& Values)
{
	return Values.IsEmpty() && Values.Num() == 0;
}

bool ReadEmptyClearsNumFVector(const TSet<FVector>& Values)
{
	return Values.IsEmpty() && Values.Num() == 0;
}

bool Verify_EmptyClearsNum()
{
	if (!EmptyClearsNum()) return false;
	if (!EmptyClearsNumBool()) return false;
	if (!EmptyClearsNumFName()) return false;
	if (!EmptyClearsNumFString()) return false;
	if (!EmptyClearsNumFVector()) return false;
	TSet<int32> Set_EmptyClearsNum;
	FillByEmptyClearsNum(Set_EmptyClearsNum);
	if (!ReadEmptyClearsNum(Set_EmptyClearsNum)) return false;
	MutateEmptyClearsNum(Set_EmptyClearsNum);
	TSet<bool> Set_EmptyClearsNumBool;
	FillByEmptyClearsNumBool(Set_EmptyClearsNumBool);
	if (!ReadEmptyClearsNumBool(Set_EmptyClearsNumBool)) return false;
	MutateEmptyClearsNumBool(Set_EmptyClearsNumBool);
	TSet<FName> Set_EmptyClearsNumFName;
	FillByEmptyClearsNumFName(Set_EmptyClearsNumFName);
	if (!ReadEmptyClearsNumFName(Set_EmptyClearsNumFName)) return false;
	MutateEmptyClearsNumFName(Set_EmptyClearsNumFName);
	TSet<FString> Set_EmptyClearsNumFString;
	FillByEmptyClearsNumFString(Set_EmptyClearsNumFString);
	if (!ReadEmptyClearsNumFString(Set_EmptyClearsNumFString)) return false;
	MutateEmptyClearsNumFString(Set_EmptyClearsNumFString);
	TSet<FVector> Set_EmptyClearsNumFVector;
	FillByEmptyClearsNumFVector(Set_EmptyClearsNumFVector);
	if (!ReadEmptyClearsNumFVector(Set_EmptyClearsNumFVector)) return false;
	MutateEmptyClearsNumFVector(Set_EmptyClearsNumFVector);
	return true;
}
/** @end */

/**
 * @begin ResetClearsNum
 * @summary Reset clears all elements while preserving allocation across pure value types.
 */
void FillByResetClearsNum(TSet<int32>& Result)
{
	Result.Add(1);
	Result.Add(2);
	Result.Reset();
}

void FillByResetClearsNumBool(TSet<bool>& Result)
{
	Result.Add(true);
	Result.Add(false);
	Result.Reset();
}

void FillByResetClearsNumFName(TSet<FName>& Result)
{
	Result.Add(FName("Red"));
	Result.Add(FName("Green"));
	Result.Reset();
}

void FillByResetClearsNumFString(TSet<FString>& Result)
{
	Result.Add("alpha");
	Result.Add("beta");
	Result.Reset();
}

void FillByResetClearsNumFVector(TSet<FVector>& Result)
{
	Result.Add(FVector(1.0f, 0.0f, 0.0f));
	Result.Add(FVector(0.0f, 1.0f, 0.0f));
	Result.Reset();
}

void MutateResetClearsNum(TSet<int32>& Values)
{
	Values.Reset();
}

void MutateResetClearsNumBool(TSet<bool>& Values)
{
	Values.Reset();
}

void MutateResetClearsNumFName(TSet<FName>& Values)
{
	Values.Reset();
}

void MutateResetClearsNumFString(TSet<FString>& Values)
{
	Values.Reset();
}

void MutateResetClearsNumFVector(TSet<FVector>& Values)
{
	Values.Reset();
}

bool ReadResetClearsNum(const TSet<int32>& Values)
{
	return Values.IsEmpty() && Values.Num() == 0;
}

bool ReadResetClearsNumBool(const TSet<bool>& Values)
{
	return Values.IsEmpty() && Values.Num() == 0;
}

bool ReadResetClearsNumFName(const TSet<FName>& Values)
{
	return Values.IsEmpty() && Values.Num() == 0;
}

bool ReadResetClearsNumFString(const TSet<FString>& Values)
{
	return Values.IsEmpty() && Values.Num() == 0;
}

bool ReadResetClearsNumFVector(const TSet<FVector>& Values)
{
	return Values.IsEmpty() && Values.Num() == 0;
}

bool ResetClearsNum()
{
	TSet<int32> Values;
	Values.Add(1);
	Values.Add(2);
	Values.Reset();
	return Values.IsEmpty() && Values.Num() == 0;
}

bool ResetClearsNumBool()
{
	TSet<bool> Values;
	Values.Add(true);
	Values.Add(false);
	Values.Reset();
	return Values.IsEmpty() && Values.Num() == 0;
}

bool ResetClearsNumFName()
{
	TSet<FName> Values;
	Values.Add(FName("Red"));
	Values.Add(FName("Green"));
	Values.Reset();
	return Values.IsEmpty() && Values.Num() == 0;
}

bool ResetClearsNumFString()
{
	TSet<FString> Values;
	Values.Add("alpha");
	Values.Add("beta");
	Values.Reset();
	return Values.IsEmpty() && Values.Num() == 0;
}

bool ResetClearsNumFVector()
{
	TSet<FVector> Values;
	Values.Add(FVector(1.0f, 0.0f, 0.0f));
	Values.Add(FVector(0.0f, 1.0f, 0.0f));
	Values.Reset();
	return Values.IsEmpty() && Values.Num() == 0;
}

bool Verify_ResetClearsNum()
{
	if (!ResetClearsNum()) return false;
	if (!ResetClearsNumBool()) return false;
	if (!ResetClearsNumFName()) return false;
	if (!ResetClearsNumFString()) return false;
	if (!ResetClearsNumFVector()) return false;
	TSet<int32> Set_ResetClearsNum;
	FillByResetClearsNum(Set_ResetClearsNum);
	if (!ReadResetClearsNum(Set_ResetClearsNum)) return false;
	MutateResetClearsNum(Set_ResetClearsNum);
	TSet<bool> Set_ResetClearsNumBool;
	FillByResetClearsNumBool(Set_ResetClearsNumBool);
	if (!ReadResetClearsNumBool(Set_ResetClearsNumBool)) return false;
	MutateResetClearsNumBool(Set_ResetClearsNumBool);
	TSet<FName> Set_ResetClearsNumFName;
	FillByResetClearsNumFName(Set_ResetClearsNumFName);
	if (!ReadResetClearsNumFName(Set_ResetClearsNumFName)) return false;
	MutateResetClearsNumFName(Set_ResetClearsNumFName);
	TSet<FString> Set_ResetClearsNumFString;
	FillByResetClearsNumFString(Set_ResetClearsNumFString);
	if (!ReadResetClearsNumFString(Set_ResetClearsNumFString)) return false;
	MutateResetClearsNumFString(Set_ResetClearsNumFString);
	TSet<FVector> Set_ResetClearsNumFVector;
	FillByResetClearsNumFVector(Set_ResetClearsNumFVector);
	if (!ReadResetClearsNumFVector(Set_ResetClearsNumFVector)) return false;
	MutateResetClearsNumFVector(Set_ResetClearsNumFVector);
	return true;
}
/** @end */
