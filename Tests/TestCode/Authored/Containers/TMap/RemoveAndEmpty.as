/**
 * @summary Pure value TMap Remove, RemoveAndCopyValue, Empty, and Reset tests.
 * @topic Containers, TMap, GameHost, Positive, JIT, RemoveAndEmpty, IsolatedEngine
 */

/**
 * @begin RemoveKeyDropsPair
 * @summary Remove deletes present keys and reports false for missing keys.
 */
void FillByRemoveKeyDropsPair(TMap<int, int>& Result)
{
	Result.Add(10, 100);
	Result.Add(20, 200);
	Result.Add(30, 300);
	Result.Remove(20);
}

void FillByRemoveKeyDropsPairBool(TMap<int, bool>& Result)
{
	Result.Add(1, true);
	Result.Add(2, false);
	Result.Add(3, true);
	Result.Remove(2);
}

void FillByRemoveKeyDropsPairFName(TMap<FName, int>& Result)
{
	Result.Add(FName("Red"), 1);
	Result.Add(FName("Green"), 2);
	Result.Add(FName("Blue"), 3);
	Result.Remove(FName("Green"));
}

void FillByRemoveKeyDropsPairFString(TMap<FString, int>& Result)
{
	Result.Add("alpha", 100);
	Result.Add("beta", 200);
	Result.Add("gamma", 300);
	Result.Remove("beta");
}

void FillByRemoveKeyDropsPairFVector(TMap<int, FVector>& Result)
{
	Result.Add(1, FVector(1.0f, 0.0f, 0.0f));
	Result.Add(2, FVector(0.0f, 1.0f, 0.0f));
	Result.Add(3, FVector(0.0f, 0.0f, 1.0f));
	Result.Remove(2);
}

void MutateRemoveKeyDropsPair(TMap<int, int>& Values)
{
	Values.Remove(20);
}

void MutateRemoveKeyDropsPairBool(TMap<int, bool>& Values)
{
	Values.Remove(2);
}

void MutateRemoveKeyDropsPairFName(TMap<FName, int>& Values)
{
	Values.Remove(FName("Green"));
}

void MutateRemoveKeyDropsPairFString(TMap<FString, int>& Values)
{
	Values.Remove("beta");
}

void MutateRemoveKeyDropsPairFVector(TMap<int, FVector>& Values)
{
	Values.Remove(2);
}

bool ReadRemoveKeyDropsPair(const TMap<int, int>& Values)
{
	return Values.Num() == 2 && Values.Contains(10) && Values.Contains(30) && !Values.Contains(20);
}

bool ReadRemoveKeyDropsPairBool(const TMap<int, bool>& Values)
{
	return Values.Num() == 2 && Values.Contains(1) && Values.Contains(3) && !Values.Contains(2);
}

bool ReadRemoveKeyDropsPairFName(const TMap<FName, int>& Values)
{
	return Values.Num() == 2 && Values.Contains(FName("Red")) && Values.Contains(FName("Blue")) && !Values.Contains(FName("Green"));
}

bool ReadRemoveKeyDropsPairFString(const TMap<FString, int>& Values)
{
	return Values.Num() == 2 && Values.Contains("alpha") && Values.Contains("gamma") && !Values.Contains("beta");
}

bool ReadRemoveKeyDropsPairFVector(const TMap<int, FVector>& Values)
{
	return Values.Num() == 2 && Values.Contains(1) && Values.Contains(3) && !Values.Contains(2);
}

bool RemoveKeyDropsPair()
{
	TMap<FName, int32> Map;
	Map.Add(FName("Alpha"), 1);
	Map.Add(FName("Beta"), 2);
	bool bRemoved = Map.Remove(FName("Alpha"));
	bool bMissing = Map.Remove(FName("Gamma"));
	return bRemoved && !bMissing && Map.Num() == 1 && Map.Contains(FName("Beta")) && !Map.Contains(FName("Alpha"));
}

bool RemoveKeyDropsPairBool()
{
	TMap<int, bool> Map;
	Map.Add(1, true);
	Map.Add(2, false);
	bool bRemoved = Map.Remove(1);
	bool bMissing = Map.Remove(99);
	return bRemoved && !bMissing && Map.Num() == 1 && Map.Contains(2) && !Map.Contains(1);
}

bool RemoveKeyDropsPairFName()
{
	TMap<FName, int> Map;
	Map.Add(FName("Red"), 1);
	Map.Add(FName("Green"), 2);
	bool bRemoved = Map.Remove(FName("Red"));
	bool bMissing = Map.Remove(FName("Missing"));
	return bRemoved && !bMissing && Map.Num() == 1 && Map.Contains(FName("Green")) && !Map.Contains(FName("Red"));
}

bool RemoveKeyDropsPairFString()
{
	TMap<FString, int> Map;
	Map.Add("alpha", 100);
	Map.Add("beta", 200);
	bool bRemoved = Map.Remove("alpha");
	bool bMissing = Map.Remove("missing");
	return bRemoved && !bMissing && Map.Num() == 1 && Map.Contains("beta") && !Map.Contains("alpha");
}

bool RemoveKeyDropsPairFVector()
{
	TMap<int, FVector> Map;
	Map.Add(1, FVector(1.0f, 0.0f, 0.0f));
	Map.Add(2, FVector(0.0f, 1.0f, 0.0f));
	bool bRemoved = Map.Remove(1);
	bool bMissing = Map.Remove(99);
	return bRemoved && !bMissing && Map.Num() == 1 && Map.Contains(2) && !Map.Contains(1);
}

bool RemoveMissing()
{
	TMap<int, int> Map;
	Map.Add(10, 100);
	return !Map.Remove(99) && Map.Num() == 1 && Map.Contains(10);
}

bool Verify_RemoveKeyDropsPair()
{
	if (!RemoveKeyDropsPair()) return false;
	if (!RemoveKeyDropsPairBool()) return false;
	if (!RemoveKeyDropsPairFName()) return false;
	if (!RemoveKeyDropsPairFString()) return false;
	if (!RemoveKeyDropsPairFVector()) return false;
	if (!RemoveMissing()) return false;
	TMap<int, int> Map_RemoveKeyDropsPair;
	FillByRemoveKeyDropsPair(Map_RemoveKeyDropsPair);
	if (!ReadRemoveKeyDropsPair(Map_RemoveKeyDropsPair)) return false;
	MutateRemoveKeyDropsPair(Map_RemoveKeyDropsPair);
	TMap<int, bool> Map_RemoveKeyDropsPairBool;
	FillByRemoveKeyDropsPairBool(Map_RemoveKeyDropsPairBool);
	if (!ReadRemoveKeyDropsPairBool(Map_RemoveKeyDropsPairBool)) return false;
	MutateRemoveKeyDropsPairBool(Map_RemoveKeyDropsPairBool);
	TMap<FName, int> Map_RemoveKeyDropsPairFName;
	FillByRemoveKeyDropsPairFName(Map_RemoveKeyDropsPairFName);
	if (!ReadRemoveKeyDropsPairFName(Map_RemoveKeyDropsPairFName)) return false;
	MutateRemoveKeyDropsPairFName(Map_RemoveKeyDropsPairFName);
	TMap<FString, int> Map_RemoveKeyDropsPairFString;
	FillByRemoveKeyDropsPairFString(Map_RemoveKeyDropsPairFString);
	if (!ReadRemoveKeyDropsPairFString(Map_RemoveKeyDropsPairFString)) return false;
	MutateRemoveKeyDropsPairFString(Map_RemoveKeyDropsPairFString);
	TMap<int, FVector> Map_RemoveKeyDropsPairFVector;
	FillByRemoveKeyDropsPairFVector(Map_RemoveKeyDropsPairFVector);
	if (!ReadRemoveKeyDropsPairFVector(Map_RemoveKeyDropsPairFVector)) return false;
	MutateRemoveKeyDropsPairFVector(Map_RemoveKeyDropsPairFVector);
	return true;
}
/** @end */

/**
 * @begin RemoveAndCopyValue
 * @summary RemoveAndCopyValue extracts and removes entries across pure value types.
 */
void FillByRemoveAndCopyValue(TMap<int, int>& Result)
{
	int OutValue = -1;
	Result.Add(10, 9);
	Result.RemoveAndCopyValue(10, OutValue);
}

void FillByRemoveAndCopyValueBool(TMap<int, bool>& Result)
{
	bool OutValue = false;
	Result.Add(1, true);
	Result.RemoveAndCopyValue(1, OutValue);
}

void FillByRemoveAndCopyValueFName(TMap<FName, int>& Result)
{
	int OutValue = -1;
	Result.Add(FName("Red"), 9);
	Result.RemoveAndCopyValue(FName("Red"), OutValue);
}

void FillByRemoveAndCopyValueFString(TMap<FString, int>& Result)
{
	int OutValue = -1;
	Result.Add("alpha", 9);
	Result.RemoveAndCopyValue("alpha", OutValue);
}

void FillByRemoveAndCopyValueFVector(TMap<int, FVector>& Result)
{
	FVector OutValue = FVector(0.0f, 0.0f, 0.0f);
	Result.Add(1, FVector(1.0f, 0.0f, 0.0f));
	Result.RemoveAndCopyValue(1, OutValue);
}

void MutateRemoveAndCopyValue(TMap<int, int>& Values)
{
	int OutValue = -1;
	Values.RemoveAndCopyValue(10, OutValue);
}

void MutateRemoveAndCopyValueBool(TMap<int, bool>& Values)
{
	bool OutValue = false;
	Values.RemoveAndCopyValue(1, OutValue);
}

void MutateRemoveAndCopyValueFName(TMap<FName, int>& Values)
{
	int OutValue = -1;
	Values.RemoveAndCopyValue(FName("Red"), OutValue);
}

void MutateRemoveAndCopyValueFString(TMap<FString, int>& Values)
{
	int OutValue = -1;
	Values.RemoveAndCopyValue("alpha", OutValue);
}

void MutateRemoveAndCopyValueFVector(TMap<int, FVector>& Values)
{
	FVector OutValue = FVector(0.0f, 0.0f, 0.0f);
	Values.RemoveAndCopyValue(1, OutValue);
}

bool ReadRemoveAndCopyValue(const TMap<int, int>& Values)
{
	return Values.IsEmpty() && Values.Num() == 0;
}

bool ReadRemoveAndCopyValueBool(const TMap<int, bool>& Values)
{
	return Values.IsEmpty() && Values.Num() == 0;
}

bool ReadRemoveAndCopyValueFName(const TMap<FName, int>& Values)
{
	return Values.IsEmpty() && Values.Num() == 0;
}

bool ReadRemoveAndCopyValueFString(const TMap<FString, int>& Values)
{
	return Values.IsEmpty() && Values.Num() == 0;
}

bool ReadRemoveAndCopyValueFVector(const TMap<int, FVector>& Values)
{
	return Values.IsEmpty() && Values.Num() == 0;
}

bool RemoveAndCopyValue()
{
	TMap<FName, int32> Map;
	Map.Add(FName("Alpha"), 9);
	int32 OutValue = -1;
	bool bRemoved = Map.RemoveAndCopyValue(FName("Alpha"), OutValue);
	int32 MissingOut = -1;
	bool bMissing = Map.RemoveAndCopyValue(FName("Alpha"), MissingOut);
	return bRemoved && OutValue == 9 && !bMissing && MissingOut == -1 && Map.IsEmpty();
}

bool RemoveAndCopyValueBool()
{
	TMap<int, bool> Map;
	Map.Add(1, true);
	bool OutValue = false;
	bool bRemoved = Map.RemoveAndCopyValue(1, OutValue);
	bool MissingOut = false;
	bool bMissing = Map.RemoveAndCopyValue(1, MissingOut);
	return bRemoved && OutValue == true && !bMissing && MissingOut == false && Map.IsEmpty();
}

bool RemoveAndCopyValueFName()
{
	TMap<FName, int> Map;
	Map.Add(FName("Red"), 9);
	int OutValue = -1;
	bool bRemoved = Map.RemoveAndCopyValue(FName("Red"), OutValue);
	int MissingOut = -1;
	bool bMissing = Map.RemoveAndCopyValue(FName("Red"), MissingOut);
	return bRemoved && OutValue == 9 && !bMissing && MissingOut == -1 && Map.IsEmpty();
}

bool RemoveAndCopyValueFString()
{
	TMap<FString, int> Map;
	Map.Add("alpha", 9);
	int OutValue = -1;
	bool bRemoved = Map.RemoveAndCopyValue("alpha", OutValue);
	int MissingOut = -1;
	bool bMissing = Map.RemoveAndCopyValue("alpha", MissingOut);
	return bRemoved && OutValue == 9 && !bMissing && MissingOut == -1 && Map.IsEmpty();
}

bool RemoveAndCopyValueFVector()
{
	TMap<int, FVector> Map;
	Map.Add(1, FVector(1.0f, 0.0f, 0.0f));
	FVector OutValue = FVector(0.0f, 0.0f, 0.0f);
	bool bRemoved = Map.RemoveAndCopyValue(1, OutValue);
	FVector MissingOut = FVector(9.0f, 9.0f, 9.0f);
	bool bMissing = Map.RemoveAndCopyValue(1, MissingOut);
	return bRemoved
		&& OutValue.Equals(FVector(1.0f, 0.0f, 0.0f))
		&& !bMissing
		&& MissingOut.Equals(FVector(9.0f, 9.0f, 9.0f))
		&& Map.IsEmpty();
}

bool Verify_RemoveAndCopyValue()
{
	if (!RemoveAndCopyValue()) return false;
	if (!RemoveAndCopyValueBool()) return false;
	if (!RemoveAndCopyValueFName()) return false;
	if (!RemoveAndCopyValueFString()) return false;
	if (!RemoveAndCopyValueFVector()) return false;
	TMap<int, int> Map_RemoveAndCopyValue;
	FillByRemoveAndCopyValue(Map_RemoveAndCopyValue);
	if (!ReadRemoveAndCopyValue(Map_RemoveAndCopyValue)) return false;
	MutateRemoveAndCopyValue(Map_RemoveAndCopyValue);
	TMap<int, bool> Map_RemoveAndCopyValueBool;
	FillByRemoveAndCopyValueBool(Map_RemoveAndCopyValueBool);
	if (!ReadRemoveAndCopyValueBool(Map_RemoveAndCopyValueBool)) return false;
	MutateRemoveAndCopyValueBool(Map_RemoveAndCopyValueBool);
	TMap<FName, int> Map_RemoveAndCopyValueFName;
	FillByRemoveAndCopyValueFName(Map_RemoveAndCopyValueFName);
	if (!ReadRemoveAndCopyValueFName(Map_RemoveAndCopyValueFName)) return false;
	MutateRemoveAndCopyValueFName(Map_RemoveAndCopyValueFName);
	TMap<FString, int> Map_RemoveAndCopyValueFString;
	FillByRemoveAndCopyValueFString(Map_RemoveAndCopyValueFString);
	if (!ReadRemoveAndCopyValueFString(Map_RemoveAndCopyValueFString)) return false;
	MutateRemoveAndCopyValueFString(Map_RemoveAndCopyValueFString);
	TMap<int, FVector> Map_RemoveAndCopyValueFVector;
	FillByRemoveAndCopyValueFVector(Map_RemoveAndCopyValueFVector);
	if (!ReadRemoveAndCopyValueFVector(Map_RemoveAndCopyValueFVector)) return false;
	MutateRemoveAndCopyValueFVector(Map_RemoveAndCopyValueFVector);
	return true;
}
/** @end */

/**
 * @begin EmptyClearsNum
 * @summary Empty clears all pairs and releases storage across pure value types.
 */
bool EmptyClearsNum()
{
	TMap<FName, int32> Map;
	Map.Add(FName("Alpha"), 1);
	Map.Empty();
	bool bDefaultEmpty = Map.IsEmpty();
	Map.Add(FName("Alpha"), 1);
	Map.Empty(4);
	return bDefaultEmpty && Map.IsEmpty() && Map.Num() == 0;
}

bool EmptyClearsNumBool()
{
	TMap<int, bool> Map;
	Map.Add(1, true);
	Map.Empty();
	bool bDefaultEmpty = Map.IsEmpty();
	Map.Add(1, true);
	Map.Empty(4);
	return bDefaultEmpty && Map.IsEmpty() && Map.Num() == 0;
}

bool EmptyClearsNumFName()
{
	TMap<FName, int> Map;
	Map.Add(FName("Red"), 1);
	Map.Empty();
	bool bDefaultEmpty = Map.IsEmpty();
	Map.Add(FName("Red"), 1);
	Map.Empty(4);
	return bDefaultEmpty && Map.IsEmpty() && Map.Num() == 0;
}

bool EmptyClearsNumFString()
{
	TMap<FString, int> Map;
	Map.Add("alpha", 100);
	Map.Empty();
	bool bDefaultEmpty = Map.IsEmpty();
	Map.Add("alpha", 100);
	Map.Empty(4);
	return bDefaultEmpty && Map.IsEmpty() && Map.Num() == 0;
}

bool EmptyClearsNumFVector()
{
	TMap<int, FVector> Map;
	Map.Add(1, FVector(1.0f, 0.0f, 0.0f));
	Map.Empty();
	bool bDefaultEmpty = Map.IsEmpty();
	Map.Add(1, FVector(1.0f, 0.0f, 0.0f));
	Map.Empty(4);
	return bDefaultEmpty && Map.IsEmpty() && Map.Num() == 0;
}

bool EmptyVersusReset()
{
	TMap<FName, int32> Emptied;
	Emptied.Add(FName("Alpha"), 1);
	Emptied.Empty();
	TMap<FName, int32> Reset;
	Reset.Add(FName("Alpha"), 1);
	Reset.Reset();
	return Emptied.IsEmpty() && Emptied.Num() == 0
		&& Reset.IsEmpty() && Reset.Num() == 0;
}

void FillByEmptyClearsNum(TMap<int, int>& Result)
{
	Result.Add(10, 100);
	Result.Add(20, 200);
	Result.Add(30, 300);
	Result.Empty();
}

void FillByEmptyClearsNumBool(TMap<int, bool>& Result)
{
	Result.Add(1, true);
	Result.Add(2, false);
	Result.Add(3, true);
	Result.Empty();
}

void FillByEmptyClearsNumFName(TMap<FName, int>& Result)
{
	Result.Add(FName("Red"), 1);
	Result.Add(FName("Green"), 2);
	Result.Add(FName("Blue"), 3);
	Result.Empty();
}

void FillByEmptyClearsNumFString(TMap<FString, int>& Result)
{
	Result.Add("alpha", 100);
	Result.Add("beta", 200);
	Result.Add("gamma", 300);
	Result.Empty();
}

void FillByEmptyClearsNumFVector(TMap<int, FVector>& Result)
{
	Result.Add(1, FVector(1.0f, 0.0f, 0.0f));
	Result.Add(2, FVector(0.0f, 1.0f, 0.0f));
	Result.Add(3, FVector(0.0f, 0.0f, 1.0f));
	Result.Empty();
}

void MutateEmptyClearsNum(TMap<int, int>& Values)
{
	Values.Empty();
}

void MutateEmptyClearsNumBool(TMap<int, bool>& Values)
{
	Values.Empty();
}

void MutateEmptyClearsNumFName(TMap<FName, int>& Values)
{
	Values.Empty();
}

void MutateEmptyClearsNumFString(TMap<FString, int>& Values)
{
	Values.Empty();
}

void MutateEmptyClearsNumFVector(TMap<int, FVector>& Values)
{
	Values.Empty();
}

bool ReadEmptyClearsNum(const TMap<int, int>& Values)
{
	return Values.IsEmpty() && Values.Num() == 0;
}

bool ReadEmptyClearsNumBool(const TMap<int, bool>& Values)
{
	return Values.IsEmpty() && Values.Num() == 0;
}

bool ReadEmptyClearsNumFName(const TMap<FName, int>& Values)
{
	return Values.IsEmpty() && Values.Num() == 0;
}

bool ReadEmptyClearsNumFString(const TMap<FString, int>& Values)
{
	return Values.IsEmpty() && Values.Num() == 0;
}

bool ReadEmptyClearsNumFVector(const TMap<int, FVector>& Values)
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
	if (!EmptyVersusReset()) return false;
	TMap<int, int> Map_EmptyClearsNum;
	FillByEmptyClearsNum(Map_EmptyClearsNum);
	if (!ReadEmptyClearsNum(Map_EmptyClearsNum)) return false;
	MutateEmptyClearsNum(Map_EmptyClearsNum);
	TMap<int, bool> Map_EmptyClearsNumBool;
	FillByEmptyClearsNumBool(Map_EmptyClearsNumBool);
	if (!ReadEmptyClearsNumBool(Map_EmptyClearsNumBool)) return false;
	MutateEmptyClearsNumBool(Map_EmptyClearsNumBool);
	TMap<FName, int> Map_EmptyClearsNumFName;
	FillByEmptyClearsNumFName(Map_EmptyClearsNumFName);
	if (!ReadEmptyClearsNumFName(Map_EmptyClearsNumFName)) return false;
	MutateEmptyClearsNumFName(Map_EmptyClearsNumFName);
	TMap<FString, int> Map_EmptyClearsNumFString;
	FillByEmptyClearsNumFString(Map_EmptyClearsNumFString);
	if (!ReadEmptyClearsNumFString(Map_EmptyClearsNumFString)) return false;
	MutateEmptyClearsNumFString(Map_EmptyClearsNumFString);
	TMap<int, FVector> Map_EmptyClearsNumFVector;
	FillByEmptyClearsNumFVector(Map_EmptyClearsNumFVector);
	if (!ReadEmptyClearsNumFVector(Map_EmptyClearsNumFVector)) return false;
	MutateEmptyClearsNumFVector(Map_EmptyClearsNumFVector);
	return true;
}
/** @end */

/**
 * @begin ResetClearsNum
 * @summary Reset clears all pairs while preserving capacity across pure value types.
 */
void FillByResetClearsNum(TMap<int, int>& Result)
{
	Result.Add(10, 100);
	Result.Add(20, 200);
	Result.Add(30, 300);
	Result.Reset();
}

void FillByResetClearsNumBool(TMap<int, bool>& Result)
{
	Result.Add(1, true);
	Result.Add(2, false);
	Result.Add(3, true);
	Result.Reset();
}

void FillByResetClearsNumFName(TMap<FName, int>& Result)
{
	Result.Add(FName("Red"), 1);
	Result.Add(FName("Green"), 2);
	Result.Add(FName("Blue"), 3);
	Result.Reset();
}

void FillByResetClearsNumFString(TMap<FString, int>& Result)
{
	Result.Add("alpha", 100);
	Result.Add("beta", 200);
	Result.Add("gamma", 300);
	Result.Reset();
}

void FillByResetClearsNumFVector(TMap<int, FVector>& Result)
{
	Result.Add(1, FVector(1.0f, 0.0f, 0.0f));
	Result.Add(2, FVector(0.0f, 1.0f, 0.0f));
	Result.Add(3, FVector(0.0f, 0.0f, 1.0f));
	Result.Reset();
}

void MutateResetClearsNum(TMap<int, int>& Values)
{
	Values.Reset();
}

void MutateResetClearsNumBool(TMap<int, bool>& Values)
{
	Values.Reset();
}

void MutateResetClearsNumFName(TMap<FName, int>& Values)
{
	Values.Reset();
}

void MutateResetClearsNumFString(TMap<FString, int>& Values)
{
	Values.Reset();
}

void MutateResetClearsNumFVector(TMap<int, FVector>& Values)
{
	Values.Reset();
}

bool ReadResetClearsNum(const TMap<int, int>& Values)
{
	return Values.Num() == 0 && Values.IsEmpty();
}

bool ReadResetClearsNumBool(const TMap<int, bool>& Values)
{
	return Values.Num() == 0 && Values.IsEmpty();
}

bool ReadResetClearsNumFName(const TMap<FName, int>& Values)
{
	return Values.Num() == 0 && Values.IsEmpty();
}

bool ReadResetClearsNumFString(const TMap<FString, int>& Values)
{
	return Values.Num() == 0 && Values.IsEmpty();
}

bool ReadResetClearsNumFVector(const TMap<int, FVector>& Values)
{
	return Values.Num() == 0 && Values.IsEmpty();
}

bool ResetClearsNum()
{
	TMap<FName, int32> Map;
	Map.Add(FName("Alpha"), 1);
	Map.Reset();
	return Map.IsEmpty() && Map.Num() == 0;
}

bool ResetClearsNumBool()
{
	TMap<int, bool> Map;
	Map.Add(1, true);
	Map.Reset();
	return Map.IsEmpty() && Map.Num() == 0;
}

bool ResetClearsNumFName()
{
	TMap<FName, int> Map;
	Map.Add(FName("Red"), 1);
	Map.Reset();
	return Map.IsEmpty() && Map.Num() == 0;
}

bool ResetClearsNumFString()
{
	TMap<FString, int> Map;
	Map.Add("alpha", 100);
	Map.Reset();
	return Map.IsEmpty() && Map.Num() == 0;
}

bool ResetClearsNumFVector()
{
	TMap<int, FVector> Map;
	Map.Add(1, FVector(1.0f, 0.0f, 0.0f));
	Map.Reset();
	return Map.IsEmpty() && Map.Num() == 0;
}

bool Verify_ResetClearsNum()
{
	if (!ResetClearsNum()) return false;
	if (!ResetClearsNumBool()) return false;
	if (!ResetClearsNumFName()) return false;
	if (!ResetClearsNumFString()) return false;
	if (!ResetClearsNumFVector()) return false;
	TMap<int, int> Map_ResetClearsNum;
	FillByResetClearsNum(Map_ResetClearsNum);
	if (!ReadResetClearsNum(Map_ResetClearsNum)) return false;
	MutateResetClearsNum(Map_ResetClearsNum);
	TMap<int, bool> Map_ResetClearsNumBool;
	FillByResetClearsNumBool(Map_ResetClearsNumBool);
	if (!ReadResetClearsNumBool(Map_ResetClearsNumBool)) return false;
	MutateResetClearsNumBool(Map_ResetClearsNumBool);
	TMap<FName, int> Map_ResetClearsNumFName;
	FillByResetClearsNumFName(Map_ResetClearsNumFName);
	if (!ReadResetClearsNumFName(Map_ResetClearsNumFName)) return false;
	MutateResetClearsNumFName(Map_ResetClearsNumFName);
	TMap<FString, int> Map_ResetClearsNumFString;
	FillByResetClearsNumFString(Map_ResetClearsNumFString);
	if (!ReadResetClearsNumFString(Map_ResetClearsNumFString)) return false;
	MutateResetClearsNumFString(Map_ResetClearsNumFString);
	TMap<int, FVector> Map_ResetClearsNumFVector;
	FillByResetClearsNumFVector(Map_ResetClearsNumFVector);
	if (!ReadResetClearsNumFVector(Map_ResetClearsNumFVector)) return false;
	MutateResetClearsNumFVector(Map_ResetClearsNumFVector);
	return true;
}
/** @end */
