/**
 * @summary Pure value TMap Add insertion and overwrite tests.
 * @topic Containers, TMap, GameHost, Positive, JIT, Add, IsolatedEngine
 */

/**
 * @begin AddPairInsertsKeyValue
 * @summary Add inserts key-value pairs across pure value types.
 */
bool AddPairInsertsKeyValue()
{
	TMap<FName, int32> Map;
	Map.Add(FName("Alpha"), 1);
	Map.Add(FName("Beta"), 2);
	return Map.Num() == 2 && Map[FName("Alpha")] == 1 && Map[FName("Beta")] == 2 && Map.Contains(FName("Beta"));
}

bool AddPairInsertsKeyValueBool()
{
	TMap<int, bool> Map;
	Map.Add(1, true);
	Map.Add(2, false);
	return Map.Num() == 2 && Map[1] == true && Map[2] == false && Map.Contains(2);
}

bool AddPairInsertsKeyValueFName()
{
	TMap<FName, int> Map;
	Map.Add(FName("Red"), 1);
	Map.Add(FName("Green"), 2);
	return Map.Num() == 2 && Map[FName("Red")] == 1 && Map[FName("Green")] == 2 && Map.Contains(FName("Green"));
}

bool AddPairInsertsKeyValueFString()
{
	TMap<FString, int> Map;
	Map.Add("alpha", 100);
	Map.Add("beta", 200);
	return Map.Num() == 2 && Map["alpha"] == 100 && Map["beta"] == 200 && Map.Contains("beta");
}

bool AddPairInsertsKeyValueFVector()
{
	TMap<int, FVector> Map;
	Map.Add(1, FVector(1.0f, 0.0f, 0.0f));
	Map.Add(2, FVector(0.0f, 1.0f, 0.0f));
	return Map.Num() == 2
		&& Map[1].Equals(FVector(1.0f, 0.0f, 0.0f))
		&& Map[2].Equals(FVector(0.0f, 1.0f, 0.0f))
		&& Map.Contains(2);
}

void FillByAddPairInsertsKeyValue(TMap<int, int>& Result)
{
	Result.Add(10, 100);
	Result.Add(20, 200);
	Result.Add(30, 300);
}

void FillByAddPairInsertsKeyValueBool(TMap<int, bool>& Result)
{
	Result.Add(1, true);
	Result.Add(2, false);
	Result.Add(3, true);
}

void FillByAddPairInsertsKeyValueFName(TMap<FName, int>& Result)
{
	Result.Add(FName("Red"), 1);
	Result.Add(FName("Green"), 2);
	Result.Add(FName("Blue"), 3);
}

void FillByAddPairInsertsKeyValueFString(TMap<FString, int>& Result)
{
	Result.Add("alpha", 100);
	Result.Add("beta", 200);
	Result.Add("gamma", 300);
}

void FillByAddPairInsertsKeyValueFVector(TMap<int, FVector>& Result)
{
	Result.Add(1, FVector(1.0f, 0.0f, 0.0f));
	Result.Add(2, FVector(0.0f, 1.0f, 0.0f));
	Result.Add(3, FVector(0.0f, 0.0f, 1.0f));
}

void MutateAddPairInsertsKeyValue(TMap<int, int>& Values)
{
	Values.Add(30, 300);
}

void MutateAddPairInsertsKeyValueBool(TMap<int, bool>& Values)
{
	Values.Add(3, true);
}

void MutateAddPairInsertsKeyValueFName(TMap<FName, int>& Values)
{
	Values.Add(FName("Blue"), 3);
}

void MutateAddPairInsertsKeyValueFString(TMap<FString, int>& Values)
{
	Values.Add("gamma", 300);
}

void MutateAddPairInsertsKeyValueFVector(TMap<int, FVector>& Values)
{
	Values.Add(3, FVector(0.0f, 0.0f, 1.0f));
}

bool ReadAddPairInsertsKeyValue(const TMap<int, int>& Values)
{
	return Values.Num() == 3
		&& Values.Contains(10) && Values.Contains(20) && Values.Contains(30)
		&& Values[10] == 100
		&& Values[20] == 200
		&& Values[30] == 300;
}

bool ReadAddPairInsertsKeyValueBool(const TMap<int, bool>& Values)
{
	return Values.Num() == 3
		&& Values.Contains(1) && Values.Contains(2) && Values.Contains(3)
		&& Values[1] == true
		&& Values[2] == false
		&& Values[3] == true;
}

bool ReadAddPairInsertsKeyValueFName(const TMap<FName, int>& Values)
{
	return Values.Num() == 3
		&& Values.Contains(FName("Red")) && Values.Contains(FName("Green")) && Values.Contains(FName("Blue"))
		&& Values[FName("Red")] == 1
		&& Values[FName("Green")] == 2
		&& Values[FName("Blue")] == 3;
}

bool ReadAddPairInsertsKeyValueFString(const TMap<FString, int>& Values)
{
	return Values.Num() == 3
		&& Values.Contains("alpha") && Values.Contains("beta") && Values.Contains("gamma")
		&& Values["alpha"] == 100
		&& Values["beta"] == 200
		&& Values["gamma"] == 300;
}

bool ReadAddPairInsertsKeyValueFVector(const TMap<int, FVector>& Values)
{
	return Values.Num() == 3
		&& Values.Contains(1) && Values.Contains(2) && Values.Contains(3)
		&& Values[1].Equals(FVector(1.0f, 0.0f, 0.0f))
		&& Values[2].Equals(FVector(0.0f, 1.0f, 0.0f))
		&& Values[3].Equals(FVector(0.0f, 0.0f, 1.0f));
}

bool Verify_AddPairInsertsKeyValue()
{
	if (!AddPairInsertsKeyValue()) return false;
	if (!AddPairInsertsKeyValueBool()) return false;
	if (!AddPairInsertsKeyValueFName()) return false;
	if (!AddPairInsertsKeyValueFString()) return false;
	if (!AddPairInsertsKeyValueFVector()) return false;
	TMap<int, int> Map_AddPairInsertsKeyValue;
	FillByAddPairInsertsKeyValue(Map_AddPairInsertsKeyValue);
	if (!ReadAddPairInsertsKeyValue(Map_AddPairInsertsKeyValue)) return false;
	MutateAddPairInsertsKeyValue(Map_AddPairInsertsKeyValue);
	TMap<int, bool> Map_AddPairInsertsKeyValueBool;
	FillByAddPairInsertsKeyValueBool(Map_AddPairInsertsKeyValueBool);
	if (!ReadAddPairInsertsKeyValueBool(Map_AddPairInsertsKeyValueBool)) return false;
	MutateAddPairInsertsKeyValueBool(Map_AddPairInsertsKeyValueBool);
	TMap<FName, int> Map_AddPairInsertsKeyValueFName;
	FillByAddPairInsertsKeyValueFName(Map_AddPairInsertsKeyValueFName);
	if (!ReadAddPairInsertsKeyValueFName(Map_AddPairInsertsKeyValueFName)) return false;
	MutateAddPairInsertsKeyValueFName(Map_AddPairInsertsKeyValueFName);
	TMap<FString, int> Map_AddPairInsertsKeyValueFString;
	FillByAddPairInsertsKeyValueFString(Map_AddPairInsertsKeyValueFString);
	if (!ReadAddPairInsertsKeyValueFString(Map_AddPairInsertsKeyValueFString)) return false;
	MutateAddPairInsertsKeyValueFString(Map_AddPairInsertsKeyValueFString);
	TMap<int, FVector> Map_AddPairInsertsKeyValueFVector;
	FillByAddPairInsertsKeyValueFVector(Map_AddPairInsertsKeyValueFVector);
	if (!ReadAddPairInsertsKeyValueFVector(Map_AddPairInsertsKeyValueFVector)) return false;
	MutateAddPairInsertsKeyValueFVector(Map_AddPairInsertsKeyValueFVector);
	return true;
}
/** @end */

/**
 * @begin AddOverwriteReplacesValue
 * @summary Add overwrites existing keys with new values across pure value types.
 */
bool AddOverwriteReplacesValue()
{
	TMap<int, int> Map;
	Map.Add(10, 100);
	if (Map.Num() != 1 || Map[10] != 100)
	{
		return false;
	}

	Map.Add(10, 999);
	return Map.Num() == 1 && Map.Contains(10) && Map[10] == 999;
}

bool AddOverwriteReplacesValueBool()
{
	TMap<int, bool> Map;
	Map.Add(1, true);
	if (Map.Num() != 1 || Map[1] != true)
	{
		return false;
	}

	Map.Add(1, false);
	return Map.Num() == 1 && Map.Contains(1) && Map[1] == false;
}

bool AddOverwriteReplacesValueFName()
{
	TMap<FName, int> Map;
	Map.Add(FName("Red"), 1);
	if (Map.Num() != 1 || Map[FName("Red")] != 1)
	{
		return false;
	}

	Map.Add(FName("Red"), 9);
	return Map.Num() == 1 && Map.Contains(FName("Red")) && Map[FName("Red")] == 9;
}

bool AddOverwriteReplacesValueFString()
{
	TMap<FString, int> Map;
	Map.Add("alpha", 100);
	if (Map.Num() != 1 || Map["alpha"] != 100)
	{
		return false;
	}

	Map.Add("alpha", 999);
	return Map.Num() == 1 && Map.Contains("alpha") && Map["alpha"] == 999;
}

bool AddOverwriteReplacesValueFVector()
{
	TMap<int, FVector> Map;
	Map.Add(1, FVector(1.0f, 0.0f, 0.0f));
	if (Map.Num() != 1 || !Map[1].Equals(FVector(1.0f, 0.0f, 0.0f)))
	{
		return false;
	}

	Map.Add(1, FVector(9.0f, 9.0f, 9.0f));
	return Map.Num() == 1 && Map.Contains(1) && Map[1].Equals(FVector(9.0f, 9.0f, 9.0f));
}

void FillByAddOverwriteReplacesValue(TMap<int, int>& Result)
{
	Result.Add(10, 100);
	Result.Add(10, 999);
}

void FillByAddOverwriteReplacesValueBool(TMap<int, bool>& Result)
{
	Result.Add(1, true);
	Result.Add(1, false);
}

void FillByAddOverwriteReplacesValueFName(TMap<FName, int>& Result)
{
	Result.Add(FName("Red"), 1);
	Result.Add(FName("Red"), 9);
}

void FillByAddOverwriteReplacesValueFString(TMap<FString, int>& Result)
{
	Result.Add("alpha", 100);
	Result.Add("alpha", 999);
}

void FillByAddOverwriteReplacesValueFVector(TMap<int, FVector>& Result)
{
	Result.Add(1, FVector(1.0f, 0.0f, 0.0f));
	Result.Add(1, FVector(9.0f, 9.0f, 9.0f));
}

void MutateAddOverwriteReplacesValue(TMap<int, int>& Values)
{
	Values.Add(10, 999);
}

void MutateAddOverwriteReplacesValueBool(TMap<int, bool>& Values)
{
	Values.Add(1, false);
}

void MutateAddOverwriteReplacesValueFName(TMap<FName, int>& Values)
{
	Values.Add(FName("Red"), 9);
}

void MutateAddOverwriteReplacesValueFString(TMap<FString, int>& Values)
{
	Values.Add("alpha", 999);
}

void MutateAddOverwriteReplacesValueFVector(TMap<int, FVector>& Values)
{
	Values.Add(1, FVector(9.0f, 9.0f, 9.0f));
}

bool ReadAddOverwriteReplacesValue(const TMap<int, int>& Values)
{
	return Values.Num() == 1 && Values.Contains(10) && Values[10] == 999;
}

bool ReadAddOverwriteReplacesValueBool(const TMap<int, bool>& Values)
{
	return Values.Num() == 1 && Values.Contains(1) && Values[1] == false;
}

bool ReadAddOverwriteReplacesValueFName(const TMap<FName, int>& Values)
{
	return Values.Num() == 1 && Values.Contains(FName("Red")) && Values[FName("Red")] == 9;
}

bool ReadAddOverwriteReplacesValueFString(const TMap<FString, int>& Values)
{
	return Values.Num() == 1 && Values.Contains("alpha") && Values["alpha"] == 999;
}

bool ReadAddOverwriteReplacesValueFVector(const TMap<int, FVector>& Values)
{
	return Values.Num() == 1 && Values.Contains(1) && Values[1].Equals(FVector(9.0f, 9.0f, 9.0f));
}

bool Verify_AddOverwriteReplacesValue()
{
	if (!AddOverwriteReplacesValue()) return false;
	if (!AddOverwriteReplacesValueBool()) return false;
	if (!AddOverwriteReplacesValueFName()) return false;
	if (!AddOverwriteReplacesValueFString()) return false;
	if (!AddOverwriteReplacesValueFVector()) return false;
	TMap<int, int> Map_AddOverwriteReplacesValue;
	FillByAddOverwriteReplacesValue(Map_AddOverwriteReplacesValue);
	if (!ReadAddOverwriteReplacesValue(Map_AddOverwriteReplacesValue)) return false;
	MutateAddOverwriteReplacesValue(Map_AddOverwriteReplacesValue);
	TMap<int, bool> Map_AddOverwriteReplacesValueBool;
	FillByAddOverwriteReplacesValueBool(Map_AddOverwriteReplacesValueBool);
	if (!ReadAddOverwriteReplacesValueBool(Map_AddOverwriteReplacesValueBool)) return false;
	MutateAddOverwriteReplacesValueBool(Map_AddOverwriteReplacesValueBool);
	TMap<FName, int> Map_AddOverwriteReplacesValueFName;
	FillByAddOverwriteReplacesValueFName(Map_AddOverwriteReplacesValueFName);
	if (!ReadAddOverwriteReplacesValueFName(Map_AddOverwriteReplacesValueFName)) return false;
	MutateAddOverwriteReplacesValueFName(Map_AddOverwriteReplacesValueFName);
	TMap<FString, int> Map_AddOverwriteReplacesValueFString;
	FillByAddOverwriteReplacesValueFString(Map_AddOverwriteReplacesValueFString);
	if (!ReadAddOverwriteReplacesValueFString(Map_AddOverwriteReplacesValueFString)) return false;
	MutateAddOverwriteReplacesValueFString(Map_AddOverwriteReplacesValueFString);
	TMap<int, FVector> Map_AddOverwriteReplacesValueFVector;
	FillByAddOverwriteReplacesValueFVector(Map_AddOverwriteReplacesValueFVector);
	if (!ReadAddOverwriteReplacesValueFVector(Map_AddOverwriteReplacesValueFVector)) return false;
	MutateAddOverwriteReplacesValueFVector(Map_AddOverwriteReplacesValueFVector);
	return true;
}
/** @end */
