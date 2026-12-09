/**
 * @summary Pure value TMap Contains, Find, FindOrAdd, indexing, Num, IsEmpty, and equality tests.
 * @topic Containers, TMap, GameHost, Positive, JIT, FindAndContains, IsolatedEngine
 */

/**
 * @begin ContainsKey
 * @summary Contains reports key presence and absence across pure value types.
 */
bool ContainsKey()
{
	TMap<int, int> Map;
	Map.Add(10, 100);
	Map.Add(20, 200);
	Map.Add(30, 300);
	return Map.Contains(10) && Map.Contains(20) && Map.Contains(30);
}

bool ContainsKeyBool()
{
	TMap<int, bool> Map;
	Map.Add(1, true);
	Map.Add(2, false);
	Map.Add(3, true);
	return Map.Contains(1) && Map.Contains(2) && Map.Contains(3);
}

bool ContainsKeyBoolIn(const TMap<int, bool>& Values)
{
	return Values.Contains(1) && Values.Contains(2) && Values.Contains(3);
}

bool ContainsKeyFName()
{
	TMap<FName, int> Map;
	Map.Add(FName("Red"), 1);
	Map.Add(FName("Green"), 2);
	Map.Add(FName("Blue"), 3);
	return Map.Contains(FName("Red")) && Map.Contains(FName("Green")) && Map.Contains(FName("Blue"));
}

bool ContainsKeyFNameIn(const TMap<FName, int>& Values)
{
	return Values.Contains(FName("Red")) && Values.Contains(FName("Green")) && Values.Contains(FName("Blue"));
}

bool ContainsKeyFString()
{
	TMap<FString, int> Map;
	Map.Add("alpha", 100);
	Map.Add("beta", 200);
	Map.Add("gamma", 300);
	return Map.Contains("alpha") && Map.Contains("beta") && Map.Contains("gamma");
}

bool ContainsKeyFStringIn(const TMap<FString, int>& Values)
{
	return Values.Contains("alpha") && Values.Contains("beta") && Values.Contains("gamma");
}

bool ContainsKeyFVector()
{
	TMap<int, FVector> Map;
	Map.Add(1, FVector(1.0f, 0.0f, 0.0f));
	Map.Add(2, FVector(0.0f, 1.0f, 0.0f));
	Map.Add(3, FVector(0.0f, 0.0f, 1.0f));
	return Map.Contains(1) && Map.Contains(2) && Map.Contains(3);
}

bool ContainsKeyFVectorIn(const TMap<int, FVector>& Values)
{
	return Values.Contains(1) && Values.Contains(2) && Values.Contains(3);
}

bool ContainsKeyIn(const TMap<int, int>& Values)
{
	return Values.Contains(10) && Values.Contains(20) && Values.Contains(30);
}

bool ContainsMissing()
{
	TMap<int, int> Map;
	Map.Add(10, 100);
	return !Map.Contains(99) && Map.Contains(10);
}

void FillByContainsKey(TMap<int, int>& Result)
{
	Result.Add(10, 100);
	Result.Add(20, 200);
	Result.Add(30, 300);
}

void FillByContainsKeyBool(TMap<int, bool>& Result)
{
	Result.Add(1, true);
	Result.Add(2, false);
	Result.Add(3, true);
}

void FillByContainsKeyFName(TMap<FName, int>& Result)
{
	Result.Add(FName("Red"), 1);
	Result.Add(FName("Green"), 2);
	Result.Add(FName("Blue"), 3);
}

void FillByContainsKeyFString(TMap<FString, int>& Result)
{
	Result.Add("alpha", 100);
	Result.Add("beta", 200);
	Result.Add("gamma", 300);
}

void FillByContainsKeyFVector(TMap<int, FVector>& Result)
{
	Result.Add(1, FVector(1.0f, 0.0f, 0.0f));
	Result.Add(2, FVector(0.0f, 1.0f, 0.0f));
	Result.Add(3, FVector(0.0f, 0.0f, 1.0f));
}

void MutateContainsKey(TMap<int, int>& Values)
{
	Values.Add(30, 300);
}

void MutateContainsKeyBool(TMap<int, bool>& Values)
{
	Values.Add(3, true);
}

void MutateContainsKeyFName(TMap<FName, int>& Values)
{
	Values.Add(FName("Blue"), 3);
}

void MutateContainsKeyFString(TMap<FString, int>& Values)
{
	Values.Add("gamma", 300);
}

void MutateContainsKeyFVector(TMap<int, FVector>& Values)
{
	Values.Add(3, FVector(0.0f, 0.0f, 1.0f));
}

bool Verify_ContainsKey()
{
	if (!ContainsKey()) return false;
	if (!ContainsKeyBool()) return false;
	if (!ContainsKeyFName()) return false;
	if (!ContainsKeyFString()) return false;
	if (!ContainsKeyFVector()) return false;
	if (!ContainsMissing()) return false;
	TMap<int, int> Map_ContainsKey;
	FillByContainsKey(Map_ContainsKey);
	if (!ContainsKeyIn(Map_ContainsKey)) return false;
	MutateContainsKey(Map_ContainsKey);
	TMap<int, bool> Map_ContainsKeyBool;
	FillByContainsKeyBool(Map_ContainsKeyBool);
	if (!ContainsKeyBoolIn(Map_ContainsKeyBool)) return false;
	MutateContainsKeyBool(Map_ContainsKeyBool);
	TMap<FName, int> Map_ContainsKeyFName;
	FillByContainsKeyFName(Map_ContainsKeyFName);
	if (!ContainsKeyFNameIn(Map_ContainsKeyFName)) return false;
	MutateContainsKeyFName(Map_ContainsKeyFName);
	TMap<FString, int> Map_ContainsKeyFString;
	FillByContainsKeyFString(Map_ContainsKeyFString);
	if (!ContainsKeyFStringIn(Map_ContainsKeyFString)) return false;
	MutateContainsKeyFString(Map_ContainsKeyFString);
	TMap<int, FVector> Map_ContainsKeyFVector;
	FillByContainsKeyFVector(Map_ContainsKeyFVector);
	if (!ContainsKeyFVectorIn(Map_ContainsKeyFVector)) return false;
	MutateContainsKeyFVector(Map_ContainsKeyFVector);
	return true;
}
/** @end */

/**
 * @begin FindValueReturnsStoredValue
 * @summary Find retrieves stored values and returns false for missing keys.
 */
void FillByFindValueReturnsStoredValue(TMap<int, int>& Result)
{
	Result.Add(10, 100);
	Result.Add(20, 200);
	Result.Add(30, 300);
}

void FillByFindValueReturnsStoredValueBool(TMap<int, bool>& Result)
{
	Result.Add(1, true);
	Result.Add(2, false);
	Result.Add(3, true);
}

void FillByFindValueReturnsStoredValueFName(TMap<FName, int>& Result)
{
	Result.Add(FName("Red"), 1);
	Result.Add(FName("Green"), 2);
	Result.Add(FName("Blue"), 3);
}

void FillByFindValueReturnsStoredValueFString(TMap<FString, int>& Result)
{
	Result.Add("alpha", 100);
	Result.Add("beta", 200);
	Result.Add("gamma", 300);
}

void FillByFindValueReturnsStoredValueFVector(TMap<int, FVector>& Result)
{
	Result.Add(1, FVector(1.0f, 0.0f, 0.0f));
	Result.Add(2, FVector(0.0f, 1.0f, 0.0f));
	Result.Add(3, FVector(0.0f, 0.0f, 1.0f));
}

bool FindMissingReturnsNull()
{
	TMap<int, int> Map;
	Map.Add(10, 100);
	int Miss = 0;
	return !Map.Find(99, Miss) && Miss == 0 && Map.Num() == 1;
}

bool FindValueReturnsStoredValue()
{
	TMap<FName, int32> Map;
	Map.Add(FName("Alpha"), 1);
	int32 Found = -1;
	bool bFound = Map.Find(FName("Alpha"), Found);
	return bFound && Found == 1;
}

bool FindValueReturnsStoredValueBool()
{
	TMap<int, bool> Map;
	Map.Add(1, true);
	bool Found = false;
	bool bFound = Map.Find(1, Found);
	return bFound && Found == true;
}

bool FindValueReturnsStoredValueFName()
{
	TMap<FName, int> Map;
	Map.Add(FName("Red"), 1);
	int Found = -1;
	bool bFound = Map.Find(FName("Red"), Found);
	return bFound && Found == 1;
}

bool FindValueReturnsStoredValueFString()
{
	TMap<FString, int> Map;
	Map.Add("alpha", 100);
	int Found = -1;
	bool bFound = Map.Find("alpha", Found);
	return bFound && Found == 100;
}

bool FindValueReturnsStoredValueFVector()
{
	TMap<int, FVector> Map;
	Map.Add(1, FVector(1.0f, 0.0f, 0.0f));
	FVector Found = FVector(0.0f, 0.0f, 0.0f);
	bool bFound = Map.Find(1, Found);
	return bFound && Found.Equals(FVector(1.0f, 0.0f, 0.0f));
}

void MutateFindValueReturnsStoredValue(TMap<int, int>& Values)
{
	Values.Add(30, 300);
}

void MutateFindValueReturnsStoredValueBool(TMap<int, bool>& Values)
{
	Values.Add(3, true);
}

void MutateFindValueReturnsStoredValueFName(TMap<FName, int>& Values)
{
	Values.Add(FName("Blue"), 3);
}

void MutateFindValueReturnsStoredValueFString(TMap<FString, int>& Values)
{
	Values.Add("gamma", 300);
}

void MutateFindValueReturnsStoredValueFVector(TMap<int, FVector>& Values)
{
	Values.Add(3, FVector(0.0f, 0.0f, 1.0f));
}

bool ReadFindValueReturnsStoredValue(const TMap<int, int>& Values)
{
	int Found = 0;
	return Values.Find(10, Found) && Found == 100 && !Values.Find(99, Found);
}

bool ReadFindValueReturnsStoredValueBool(const TMap<int, bool>& Values)
{
	bool Found = false;
	return Values.Find(1, Found) && Found == true && !Values.Find(99, Found);
}

bool ReadFindValueReturnsStoredValueFName(const TMap<FName, int>& Values)
{
	int Found = 0;
	return Values.Find(FName("Red"), Found) && Found == 1 && !Values.Find(FName("Missing"), Found);
}

bool ReadFindValueReturnsStoredValueFString(const TMap<FString, int>& Values)
{
	int Found = 0;
	return Values.Find("alpha", Found) && Found == 100 && !Values.Find("missing", Found);
}

bool ReadFindValueReturnsStoredValueFVector(const TMap<int, FVector>& Values)
{
	FVector Found = FVector(0.0f, 0.0f, 0.0f);
	return Values.Find(1, Found) && Found.Equals(FVector(1.0f, 0.0f, 0.0f)) && !Values.Find(99, Found);
}

bool Verify_FindValueReturnsStoredValue()
{
	if (!FindMissingReturnsNull()) return false;
	if (!FindValueReturnsStoredValue()) return false;
	if (!FindValueReturnsStoredValueBool()) return false;
	if (!FindValueReturnsStoredValueFName()) return false;
	if (!FindValueReturnsStoredValueFString()) return false;
	if (!FindValueReturnsStoredValueFVector()) return false;
	TMap<int, int> Map_FindValueReturnsStoredValue;
	FillByFindValueReturnsStoredValue(Map_FindValueReturnsStoredValue);
	if (!ReadFindValueReturnsStoredValue(Map_FindValueReturnsStoredValue)) return false;
	MutateFindValueReturnsStoredValue(Map_FindValueReturnsStoredValue);
	TMap<int, bool> Map_FindValueReturnsStoredValueBool;
	FillByFindValueReturnsStoredValueBool(Map_FindValueReturnsStoredValueBool);
	if (!ReadFindValueReturnsStoredValueBool(Map_FindValueReturnsStoredValueBool)) return false;
	MutateFindValueReturnsStoredValueBool(Map_FindValueReturnsStoredValueBool);
	TMap<FName, int> Map_FindValueReturnsStoredValueFName;
	FillByFindValueReturnsStoredValueFName(Map_FindValueReturnsStoredValueFName);
	if (!ReadFindValueReturnsStoredValueFName(Map_FindValueReturnsStoredValueFName)) return false;
	MutateFindValueReturnsStoredValueFName(Map_FindValueReturnsStoredValueFName);
	TMap<FString, int> Map_FindValueReturnsStoredValueFString;
	FillByFindValueReturnsStoredValueFString(Map_FindValueReturnsStoredValueFString);
	if (!ReadFindValueReturnsStoredValueFString(Map_FindValueReturnsStoredValueFString)) return false;
	MutateFindValueReturnsStoredValueFString(Map_FindValueReturnsStoredValueFString);
	TMap<int, FVector> Map_FindValueReturnsStoredValueFVector;
	FillByFindValueReturnsStoredValueFVector(Map_FindValueReturnsStoredValueFVector);
	if (!ReadFindValueReturnsStoredValueFVector(Map_FindValueReturnsStoredValueFVector)) return false;
	MutateFindValueReturnsStoredValueFVector(Map_FindValueReturnsStoredValueFVector);
	return true;
}
/** @end */

/**
 * @begin FindOrAddInserts
 * @summary FindOrAdd inserts default-constructed entries for missing keys.
 */
void FillByFindOrAddInserts(TMap<int, int>& Result)
{
	Result.FindOrAdd(10) = 100;
	Result.FindOrAdd(20) = 200;
	Result.FindOrAdd(30) = 300;
}

void FillByFindOrAddInsertsBool(TMap<int, bool>& Result)
{
	Result.FindOrAdd(1) = true;
	Result.FindOrAdd(2) = false;
	Result.FindOrAdd(3) = true;
}

void FillByFindOrAddInsertsFName(TMap<FName, int>& Result)
{
	Result.FindOrAdd(FName("Red")) = 1;
	Result.FindOrAdd(FName("Green")) = 2;
	Result.FindOrAdd(FName("Blue")) = 3;
}

void FillByFindOrAddInsertsFString(TMap<FString, int>& Result)
{
	Result.FindOrAdd("alpha") = 100;
	Result.FindOrAdd("beta") = 200;
	Result.FindOrAdd("gamma") = 300;
}

void FillByFindOrAddInsertsFVector(TMap<int, FVector>& Result)
{
	Result.FindOrAdd(1) = FVector(1.0f, 0.0f, 0.0f);
	Result.FindOrAdd(2) = FVector(0.0f, 1.0f, 0.0f);
	Result.FindOrAdd(3) = FVector(0.0f, 0.0f, 1.0f);
}

bool FindOrAddInserts()
{
	TMap<int, int> Map;
	int Added = Map.FindOrAdd(20);
	return Added == 0 && Map.Num() == 1 && Map.Contains(20) && Map[20] == 0;
}

bool FindOrAddInsertsBool()
{
	TMap<int, bool> Map;
	bool Added = Map.FindOrAdd(2);
	return Added == false && Map.Num() == 1 && Map.Contains(2) && Map[2] == false;
}

bool FindOrAddInsertsFName()
{
	TMap<FName, int> Map;
	int Added = Map.FindOrAdd(FName("Green"));
	return Added == 0 && Map.Num() == 1 && Map.Contains(FName("Green")) && Map[FName("Green")] == 0;
}

bool FindOrAddInsertsFString()
{
	TMap<FString, int> Map;
	int Added = Map.FindOrAdd("beta");
	return Added == 0 && Map.Num() == 1 && Map.Contains("beta") && Map["beta"] == 0;
}

bool FindOrAddInsertsFVector()
{
	TMap<int, FVector> Map;
	FVector Added = Map.FindOrAdd(2);
	return Added.Equals(FVector(0.0f, 0.0f, 0.0f))
		&& Map.Num() == 1
		&& Map.Contains(2)
		&& Map[2].Equals(FVector(0.0f, 0.0f, 0.0f));
}

void MutateFindOrAddInserts(TMap<int, int>& Values)
{
	Values.FindOrAdd(30) = 300;
}

void MutateFindOrAddInsertsBool(TMap<int, bool>& Values)
{
	Values.FindOrAdd(3) = true;
}

void MutateFindOrAddInsertsFName(TMap<FName, int>& Values)
{
	Values.FindOrAdd(FName("Blue")) = 3;
}

void MutateFindOrAddInsertsFString(TMap<FString, int>& Values)
{
	Values.FindOrAdd("gamma") = 300;
}

void MutateFindOrAddInsertsFVector(TMap<int, FVector>& Values)
{
	Values.FindOrAdd(3) = FVector(0.0f, 0.0f, 1.0f);
}

bool ReadFindOrAddInserts(const TMap<int, int>& Values)
{
	return Values.Num() == 3 && Values.Contains(10) && Values.Contains(20) && Values.Contains(30);
}

bool ReadFindOrAddInsertsBool(const TMap<int, bool>& Values)
{
	return Values.Num() == 3 && Values.Contains(1) && Values.Contains(2) && Values.Contains(3);
}

bool ReadFindOrAddInsertsFName(const TMap<FName, int>& Values)
{
	return Values.Num() == 3 && Values.Contains(FName("Red")) && Values.Contains(FName("Green")) && Values.Contains(FName("Blue"));
}

bool ReadFindOrAddInsertsFString(const TMap<FString, int>& Values)
{
	return Values.Num() == 3 && Values.Contains("alpha") && Values.Contains("beta") && Values.Contains("gamma");
}

bool ReadFindOrAddInsertsFVector(const TMap<int, FVector>& Values)
{
	return Values.Num() == 3 && Values.Contains(1) && Values.Contains(2) && Values.Contains(3);
}

bool Verify_FindOrAddInserts()
{
	if (!FindOrAddInserts()) return false;
	if (!FindOrAddInsertsBool()) return false;
	if (!FindOrAddInsertsFName()) return false;
	if (!FindOrAddInsertsFString()) return false;
	if (!FindOrAddInsertsFVector()) return false;
	TMap<int, int> Map_FindOrAddInserts;
	FillByFindOrAddInserts(Map_FindOrAddInserts);
	if (!ReadFindOrAddInserts(Map_FindOrAddInserts)) return false;
	MutateFindOrAddInserts(Map_FindOrAddInserts);
	TMap<int, bool> Map_FindOrAddInsertsBool;
	FillByFindOrAddInsertsBool(Map_FindOrAddInsertsBool);
	if (!ReadFindOrAddInsertsBool(Map_FindOrAddInsertsBool)) return false;
	MutateFindOrAddInsertsBool(Map_FindOrAddInsertsBool);
	TMap<FName, int> Map_FindOrAddInsertsFName;
	FillByFindOrAddInsertsFName(Map_FindOrAddInsertsFName);
	if (!ReadFindOrAddInsertsFName(Map_FindOrAddInsertsFName)) return false;
	MutateFindOrAddInsertsFName(Map_FindOrAddInsertsFName);
	TMap<FString, int> Map_FindOrAddInsertsFString;
	FillByFindOrAddInsertsFString(Map_FindOrAddInsertsFString);
	if (!ReadFindOrAddInsertsFString(Map_FindOrAddInsertsFString)) return false;
	MutateFindOrAddInsertsFString(Map_FindOrAddInsertsFString);
	TMap<int, FVector> Map_FindOrAddInsertsFVector;
	FillByFindOrAddInsertsFVector(Map_FindOrAddInsertsFVector);
	if (!ReadFindOrAddInsertsFVector(Map_FindOrAddInsertsFVector)) return false;
	MutateFindOrAddInsertsFVector(Map_FindOrAddInsertsFVector);
	return true;
}
/** @end */

/**
 * @begin FindOrAddReturnsExisting
 * @summary FindOrAdd returns a reference to existing entries without overwriting.
 */
void FillByFindOrAddReturnsExisting(TMap<int, int>& Result)
{
	Result.FindOrAdd(10, 9);
	Result.FindOrAdd(10, 3);
}

void FillByFindOrAddReturnsExistingBool(TMap<int, bool>& Result)
{
	Result.FindOrAdd(1, true);
	Result.FindOrAdd(1, false);
}

void FillByFindOrAddReturnsExistingFName(TMap<FName, int>& Result)
{
	Result.FindOrAdd(FName("Delta"), 9);
	Result.FindOrAdd(FName("Delta"), 3);
}

void FillByFindOrAddReturnsExistingFString(TMap<FString, int>& Result)
{
	Result.FindOrAdd("delta", 9);
	Result.FindOrAdd("delta", 3);
}

void FillByFindOrAddReturnsExistingFVector(TMap<int, FVector>& Result)
{
	Result.FindOrAdd(1, FVector(1.0f, 0.0f, 0.0f));
	Result.FindOrAdd(1, FVector(9.0f, 9.0f, 9.0f));
}

bool FindOrAddReturnsExisting()
{
	TMap<FName, int32> Map;
	int32& WithDefault = Map.FindOrAdd(FName("Delta"), 9);
	int32& Existing = Map.FindOrAdd(FName("Delta"), 3);
	return WithDefault == 9 && Map[FName("Delta")] == 9 && Existing == 9;
}

bool FindOrAddReturnsExistingBool()
{
	TMap<int, bool> Map;
	bool& WithDefault = Map.FindOrAdd(1, true);
	bool& Existing = Map.FindOrAdd(1, false);
	return WithDefault == true && Map[1] == true && Existing == true;
}

bool FindOrAddReturnsExistingFName()
{
	TMap<FName, int> Map;
	int& WithDefault = Map.FindOrAdd(FName("Delta"), 9);
	int& Existing = Map.FindOrAdd(FName("Delta"), 3);
	return WithDefault == 9 && Map[FName("Delta")] == 9 && Existing == 9;
}

bool FindOrAddReturnsExistingFString()
{
	TMap<FString, int> Map;
	int& WithDefault = Map.FindOrAdd("delta", 9);
	int& Existing = Map.FindOrAdd("delta", 3);
	return WithDefault == 9 && Map["delta"] == 9 && Existing == 9;
}

bool FindOrAddReturnsExistingFVector()
{
	TMap<int, FVector> Map;
	FVector& WithDefault = Map.FindOrAdd(1, FVector(1.0f, 0.0f, 0.0f));
	FVector& Existing = Map.FindOrAdd(1, FVector(9.0f, 9.0f, 9.0f));
	return WithDefault.Equals(FVector(1.0f, 0.0f, 0.0f))
		&& Map[1].Equals(FVector(1.0f, 0.0f, 0.0f))
		&& Existing.Equals(FVector(1.0f, 0.0f, 0.0f));
}

void MutateFindOrAddReturnsExisting(TMap<int, int>& Values)
{
	Values.FindOrAdd(10, 3);
}

void MutateFindOrAddReturnsExistingBool(TMap<int, bool>& Values)
{
	Values.FindOrAdd(1, false);
}

void MutateFindOrAddReturnsExistingFName(TMap<FName, int>& Values)
{
	Values.FindOrAdd(FName("Delta"), 3);
}

void MutateFindOrAddReturnsExistingFString(TMap<FString, int>& Values)
{
	Values.FindOrAdd("delta", 3);
}

void MutateFindOrAddReturnsExistingFVector(TMap<int, FVector>& Values)
{
	Values.FindOrAdd(1, FVector(9.0f, 9.0f, 9.0f));
}

bool ReadFindOrAddReturnsExisting(const TMap<int, int>& Values)
{
	return Values.Num() == 1 && Values.Contains(10) && Values[10] == 9;
}

bool ReadFindOrAddReturnsExistingBool(const TMap<int, bool>& Values)
{
	return Values.Num() == 1 && Values.Contains(1) && Values[1] == true;
}

bool ReadFindOrAddReturnsExistingFName(const TMap<FName, int>& Values)
{
	return Values.Num() == 1 && Values.Contains(FName("Delta")) && Values[FName("Delta")] == 9;
}

bool ReadFindOrAddReturnsExistingFString(const TMap<FString, int>& Values)
{
	return Values.Num() == 1 && Values.Contains("delta") && Values["delta"] == 9;
}

bool ReadFindOrAddReturnsExistingFVector(const TMap<int, FVector>& Values)
{
	return Values.Num() == 1 && Values.Contains(1) && Values[1].Equals(FVector(1.0f, 0.0f, 0.0f));
}

bool Verify_FindOrAddReturnsExisting()
{
	if (!FindOrAddReturnsExisting()) return false;
	if (!FindOrAddReturnsExistingBool()) return false;
	if (!FindOrAddReturnsExistingFName()) return false;
	if (!FindOrAddReturnsExistingFString()) return false;
	if (!FindOrAddReturnsExistingFVector()) return false;
	TMap<int, int> Map_FindOrAddReturnsExisting;
	FillByFindOrAddReturnsExisting(Map_FindOrAddReturnsExisting);
	if (!ReadFindOrAddReturnsExisting(Map_FindOrAddReturnsExisting)) return false;
	MutateFindOrAddReturnsExisting(Map_FindOrAddReturnsExisting);
	TMap<int, bool> Map_FindOrAddReturnsExistingBool;
	FillByFindOrAddReturnsExistingBool(Map_FindOrAddReturnsExistingBool);
	if (!ReadFindOrAddReturnsExistingBool(Map_FindOrAddReturnsExistingBool)) return false;
	MutateFindOrAddReturnsExistingBool(Map_FindOrAddReturnsExistingBool);
	TMap<FName, int> Map_FindOrAddReturnsExistingFName;
	FillByFindOrAddReturnsExistingFName(Map_FindOrAddReturnsExistingFName);
	if (!ReadFindOrAddReturnsExistingFName(Map_FindOrAddReturnsExistingFName)) return false;
	MutateFindOrAddReturnsExistingFName(Map_FindOrAddReturnsExistingFName);
	TMap<FString, int> Map_FindOrAddReturnsExistingFString;
	FillByFindOrAddReturnsExistingFString(Map_FindOrAddReturnsExistingFString);
	if (!ReadFindOrAddReturnsExistingFString(Map_FindOrAddReturnsExistingFString)) return false;
	MutateFindOrAddReturnsExistingFString(Map_FindOrAddReturnsExistingFString);
	TMap<int, FVector> Map_FindOrAddReturnsExistingFVector;
	FillByFindOrAddReturnsExistingFVector(Map_FindOrAddReturnsExistingFVector);
	if (!ReadFindOrAddReturnsExistingFVector(Map_FindOrAddReturnsExistingFVector)) return false;
	MutateFindOrAddReturnsExistingFVector(Map_FindOrAddReturnsExistingFVector);
	return true;
}
/** @end */

/**
 * @begin IndexAccess
 * @summary Operator [] reads and writes stored values across pure value types.
 */
void FillByIndexAccessBool(TMap<int, bool>& Result)
{
	Result.Add(1, true);
	Result.Add(2, false);
	Result.Add(3, true);
}

void FillByIndexAccessFName(TMap<FName, int>& Result)
{
	Result.Add(FName("Red"), 1);
	Result.Add(FName("Green"), 2);
	Result.Add(FName("Blue"), 3);
}

void FillByIndexAccessFString(TMap<FString, int>& Result)
{
	Result.Add("alpha", 100);
	Result.Add("beta", 200);
	Result.Add("gamma", 300);
}

void FillByIndexAccessFVector(TMap<int, FVector>& Result)
{
	Result.Add(1, FVector(1.0f, 0.0f, 0.0f));
	Result.Add(2, FVector(0.0f, 1.0f, 0.0f));
	Result.Add(3, FVector(0.0f, 0.0f, 1.0f));
}

void FillByIndexAccessReadsStoredValue(TMap<int, int>& Result)
{
	Result.Add(10, 100);
	Result.Add(20, 200);
	Result.Add(30, 300);
}

bool IndexAccessBool()
{
	TMap<int, bool> Map;
	Map.Add(1, true);
	if (Map[1] != true)
	{
		return false;
	}

	Map[1] = false;
	return Map[1] == false && Map.Num() == 1;
}

bool IndexAccessBoolIn(const TMap<int, bool>& Values)
{
	return Values.Num() == 3
		&& Values[1] == true
		&& Values[2] == false
		&& Values[3] == true;
}

bool IndexAccessFName()
{
	TMap<FName, int> Map;
	Map.Add(FName("Red"), 1);
	if (Map[FName("Red")] != 1)
	{
		return false;
	}

	Map[FName("Red")] = 9;
	return Map[FName("Red")] == 9 && Map.Num() == 1;
}

bool IndexAccessFNameIn(const TMap<FName, int>& Values)
{
	return Values.Num() == 3
		&& Values[FName("Red")] == 1
		&& Values[FName("Green")] == 2
		&& Values[FName("Blue")] == 3;
}

bool IndexAccessFString()
{
	TMap<FString, int> Map;
	Map.Add("alpha", 100);
	if (Map["alpha"] != 100)
	{
		return false;
	}

	Map["alpha"] = 999;
	return Map["alpha"] == 999 && Map.Num() == 1;
}

bool IndexAccessFStringIn(const TMap<FString, int>& Values)
{
	return Values.Num() == 3
		&& Values["alpha"] == 100
		&& Values["beta"] == 200
		&& Values["gamma"] == 300;
}

bool IndexAccessFVector()
{
	TMap<int, FVector> Map;
	Map.Add(1, FVector(1.0f, 0.0f, 0.0f));
	if (!Map[1].Equals(FVector(1.0f, 0.0f, 0.0f)))
	{
		return false;
	}

	Map[1] = FVector(9.0f, 9.0f, 9.0f);
	return Map[1].Equals(FVector(9.0f, 9.0f, 9.0f)) && Map.Num() == 1;
}

bool IndexAccessFVectorIn(const TMap<int, FVector>& Values)
{
	return Values.Num() == 3
		&& Values[1].Equals(FVector(1.0f, 0.0f, 0.0f))
		&& Values[2].Equals(FVector(0.0f, 1.0f, 0.0f))
		&& Values[3].Equals(FVector(0.0f, 0.0f, 1.0f));
}

bool IndexAccessIn(const TMap<int, int>& Values)
{
	return Values.Num() == 3
		&& Values[10] == 100
		&& Values[20] == 200
		&& Values[30] == 300;
}

bool IndexAccessReadsStoredValue()
{
	TMap<int, int> Map;
	Map.Add(10, 100);
	if (Map[10] != 100)
	{
		return false;
	}

	Map[10] = 999;
	return Map[10] == 999 && Map.Num() == 1;
}

void MutateIndexAccessBool(TMap<int, bool>& Values)
{
	Values[1] = false;
}

void MutateIndexAccessFName(TMap<FName, int>& Values)
{
	Values[FName("Red")] = 9;
}

void MutateIndexAccessFString(TMap<FString, int>& Values)
{
	Values["alpha"] = 999;
}

void MutateIndexAccessFVector(TMap<int, FVector>& Values)
{
	Values[1] = FVector(9.0f, 9.0f, 9.0f);
}

void MutateIndexAccessReadsStoredValue(TMap<int, int>& Values)
{
	Values[10] = 999;
}

bool Verify_IndexAccess()
{
	if (!IndexAccessBool()) return false;
	if (!IndexAccessFName()) return false;
	if (!IndexAccessFString()) return false;
	if (!IndexAccessFVector()) return false;
	if (!IndexAccessReadsStoredValue()) return false;
	TMap<int, int> Map_IndexAccess;
	FillByIndexAccessReadsStoredValue(Map_IndexAccess);
	if (!IndexAccessIn(Map_IndexAccess)) return false;
	MutateIndexAccessReadsStoredValue(Map_IndexAccess);
	TMap<int, bool> Map_IndexAccessBool;
	FillByIndexAccessBool(Map_IndexAccessBool);
	if (!IndexAccessBoolIn(Map_IndexAccessBool)) return false;
	MutateIndexAccessBool(Map_IndexAccessBool);
	TMap<FName, int> Map_IndexAccessFName;
	FillByIndexAccessFName(Map_IndexAccessFName);
	if (!IndexAccessFNameIn(Map_IndexAccessFName)) return false;
	MutateIndexAccessFName(Map_IndexAccessFName);
	TMap<FString, int> Map_IndexAccessFString;
	FillByIndexAccessFString(Map_IndexAccessFString);
	if (!IndexAccessFStringIn(Map_IndexAccessFString)) return false;
	MutateIndexAccessFString(Map_IndexAccessFString);
	TMap<int, FVector> Map_IndexAccessFVector;
	FillByIndexAccessFVector(Map_IndexAccessFVector);
	if (!IndexAccessFVectorIn(Map_IndexAccessFVector)) return false;
	MutateIndexAccessFVector(Map_IndexAccessFVector);
	return true;
}
/** @end */

/**
 * @begin NumAndPredicates
 * @summary Num, IsEmpty, and map equality comparisons across pure value types.
 */
bool EqualityComparesPairs()
{
	TMap<FName, int32> Left;
	Left.Add(FName("Alpha"), 1);
	Left.Add(FName("Beta"), 2);
	TMap<FName, int32> Right;
	Right.Add(FName("Beta"), 2);
	Right.Add(FName("Alpha"), 1);
	TMap<FName, int32> EmptyLeft;
	TMap<FName, int32> EmptyRight;
	TMap<FName, int32> Different;
	Different.Add(FName("Alpha"), 1);
	return Left == Right && EmptyLeft == EmptyRight && !(Left == EmptyLeft) && !(Left == Different);
}

void FillByNumCountsPairs(TMap<int, int>& Result)
{
	Result.Add(10, 100);
	Result.Add(20, 200);
	Result.Add(30, 300);
}

void FillByNumCountsPairsBool(TMap<int, bool>& Result)
{
	Result.Add(1, true);
	Result.Add(2, false);
	Result.Add(3, true);
}

void FillByNumCountsPairsFName(TMap<FName, int>& Result)
{
	Result.Add(FName("Red"), 1);
	Result.Add(FName("Green"), 2);
	Result.Add(FName("Blue"), 3);
}

void FillByNumCountsPairsFString(TMap<FString, int>& Result)
{
	Result.Add("alpha", 100);
	Result.Add("beta", 200);
	Result.Add("gamma", 300);
}

void FillByNumCountsPairsFVector(TMap<int, FVector>& Result)
{
	Result.Add(1, FVector(1.0f, 0.0f, 0.0f));
	Result.Add(2, FVector(0.0f, 1.0f, 0.0f));
	Result.Add(3, FVector(0.0f, 0.0f, 1.0f));
}

bool IsEmptyTracksNum()
{
	TMap<FName, int32> Empty;
	TMap<FName, int32> Map;
	Map.Add(FName("Alpha"), 1);
	return Empty.IsEmpty() && !Map.IsEmpty();
}

void MutateNumCountsPairs(TMap<int, int>& Values)
{
	Values.Add(30, 300);
}

void MutateNumCountsPairsBool(TMap<int, bool>& Values)
{
	Values.Add(3, true);
}

void MutateNumCountsPairsFName(TMap<FName, int>& Values)
{
	Values.Add(FName("Blue"), 3);
}

void MutateNumCountsPairsFString(TMap<FString, int>& Values)
{
	Values.Add("gamma", 300);
}

void MutateNumCountsPairsFVector(TMap<int, FVector>& Values)
{
	Values.Add(3, FVector(0.0f, 0.0f, 1.0f));
}

bool NumCountsPairs()
{
	TMap<int, int> Map;
	if (Map.Num() != 0)
	{
		return false;
	}

	Map.Add(10, 100);
	if (Map.Num() != 1)
	{
		return false;
	}

	Map.Add(20, 200);
	Map.Add(10, 999);
	return Map.Num() == 2;
}

bool NumCountsPairsBool()
{
	TMap<int, bool> Map;
	if (Map.Num() != 0)
	{
		return false;
	}

	Map.Add(1, true);
	if (Map.Num() != 1)
	{
		return false;
	}

	Map.Add(2, false);
	Map.Add(1, false);
	return Map.Num() == 2;
}

bool NumCountsPairsBoolIn(const TMap<int, bool>& Values)
{
	return Values.Num() == 3;
}

bool NumCountsPairsFName()
{
	TMap<FName, int> Map;
	if (Map.Num() != 0)
	{
		return false;
	}

	Map.Add(FName("Red"), 1);
	if (Map.Num() != 1)
	{
		return false;
	}

	Map.Add(FName("Green"), 2);
	Map.Add(FName("Red"), 9);
	return Map.Num() == 2;
}

bool NumCountsPairsFNameIn(const TMap<FName, int>& Values)
{
	return Values.Num() == 3;
}

bool NumCountsPairsFString()
{
	TMap<FString, int> Map;
	if (Map.Num() != 0)
	{
		return false;
	}

	Map.Add("alpha", 100);
	if (Map.Num() != 1)
	{
		return false;
	}

	Map.Add("beta", 200);
	Map.Add("alpha", 999);
	return Map.Num() == 2;
}

bool NumCountsPairsFStringIn(const TMap<FString, int>& Values)
{
	return Values.Num() == 3;
}

bool NumCountsPairsFVector()
{
	TMap<int, FVector> Map;
	if (Map.Num() != 0)
	{
		return false;
	}

	Map.Add(1, FVector(1.0f, 0.0f, 0.0f));
	if (Map.Num() != 1)
	{
		return false;
	}

	Map.Add(2, FVector(0.0f, 1.0f, 0.0f));
	Map.Add(1, FVector(9.0f, 9.0f, 9.0f));
	return Map.Num() == 2;
}

bool NumCountsPairsFVectorIn(const TMap<int, FVector>& Values)
{
	return Values.Num() == 3;
}

bool NumCountsPairsIn(const TMap<int, int>& Values)
{
	return Values.Num() == 3;
}

bool Verify_NumAndPredicates()
{
	if (!EqualityComparesPairs()) return false;
	if (!IsEmptyTracksNum()) return false;
	if (!NumCountsPairs()) return false;
	if (!NumCountsPairsBool()) return false;
	if (!NumCountsPairsFName()) return false;
	if (!NumCountsPairsFString()) return false;
	if (!NumCountsPairsFVector()) return false;
	TMap<int, int> Map_NumCountsPairs;
	FillByNumCountsPairs(Map_NumCountsPairs);
	if (!NumCountsPairsIn(Map_NumCountsPairs)) return false;
	MutateNumCountsPairs(Map_NumCountsPairs);
	TMap<int, bool> Map_NumCountsPairsBool;
	FillByNumCountsPairsBool(Map_NumCountsPairsBool);
	if (!NumCountsPairsBoolIn(Map_NumCountsPairsBool)) return false;
	MutateNumCountsPairsBool(Map_NumCountsPairsBool);
	TMap<FName, int> Map_NumCountsPairsFName;
	FillByNumCountsPairsFName(Map_NumCountsPairsFName);
	if (!NumCountsPairsFNameIn(Map_NumCountsPairsFName)) return false;
	MutateNumCountsPairsFName(Map_NumCountsPairsFName);
	TMap<FString, int> Map_NumCountsPairsFString;
	FillByNumCountsPairsFString(Map_NumCountsPairsFString);
	if (!NumCountsPairsFStringIn(Map_NumCountsPairsFString)) return false;
	MutateNumCountsPairsFString(Map_NumCountsPairsFString);
	TMap<int, FVector> Map_NumCountsPairsFVector;
	FillByNumCountsPairsFVector(Map_NumCountsPairsFVector);
	if (!NumCountsPairsFVectorIn(Map_NumCountsPairsFVector)) return false;
	MutateNumCountsPairsFVector(Map_NumCountsPairsFVector);
	return true;
}
/** @end */
