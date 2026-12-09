/**
 * @summary Pure value TMap GetKeys, GetValues, foreach, and iterator tests.
 * @topic Containers, TMap, GameHost, Positive, JIT, KeysValuesAndIterators, IsolatedEngine
 */

/**
 * @begin GetKeysListsPresentKeys
 * @summary GetKeys collects all stored keys across pure value types.
 */
void FillByGetKeysListsPresentKeys(TMap<int, int>& Result)
{
	Result.Add(10, 100);
	Result.Add(20, 200);
	Result.Add(30, 300);
}

void FillByGetKeysListsPresentKeysBool(TMap<int, bool>& Result)
{
	Result.Add(1, true);
	Result.Add(2, false);
	Result.Add(3, true);
}

void FillByGetKeysListsPresentKeysFName(TMap<FName, int>& Result)
{
	Result.Add(FName("Red"), 1);
	Result.Add(FName("Green"), 2);
	Result.Add(FName("Blue"), 3);
}

void FillByGetKeysListsPresentKeysFString(TMap<FString, int>& Result)
{
	Result.Add("alpha", 100);
	Result.Add("beta", 200);
	Result.Add("gamma", 300);
}

void FillByGetKeysListsPresentKeysFVector(TMap<int, FVector>& Result)
{
	Result.Add(1, FVector(1.0f, 0.0f, 0.0f));
	Result.Add(2, FVector(0.0f, 1.0f, 0.0f));
	Result.Add(3, FVector(0.0f, 0.0f, 1.0f));
}

bool GetKeysListsPresentKeys()
{
	TMap<FName, int32> Map;
	Map.Add(FName("Alpha"), 1);
	Map.Add(FName("Beta"), 2);
	TArray<FName> OutKeys;
	OutKeys.Add(NAME_None);
	int Before = OutKeys.Num();
	Map.GetKeys(OutKeys);
	int After = OutKeys.Num();
	return After == Before + 2
		&& OutKeys[After - 1] == NAME_None
		&& OutKeys.Contains(FName("Alpha"))
		&& OutKeys.Contains(FName("Beta"));
}

bool GetKeysListsPresentKeysBool()
{
	TMap<int, bool> Map;
	Map.Add(1, true);
	Map.Add(2, false);
	TArray<int> Keys;
	Map.GetKeys(Keys);
	return Keys.Num() == 2 && Keys.Contains(1) && Keys.Contains(2);
}

bool GetKeysListsPresentKeysFName()
{
	TMap<FName, int> Map;
	Map.Add(FName("Red"), 1);
	Map.Add(FName("Green"), 2);
	TArray<FName> Keys;
	Map.GetKeys(Keys);
	return Keys.Num() == 2 && Keys.Contains(FName("Red")) && Keys.Contains(FName("Green"));
}

bool GetKeysListsPresentKeysFString()
{
	TMap<FString, int> Map;
	Map.Add("alpha", 100);
	Map.Add("beta", 200);
	TArray<FString> Keys;
	Map.GetKeys(Keys);
	return Keys.Num() == 2 && Keys.Contains("alpha") && Keys.Contains("beta");
}

bool GetKeysListsPresentKeysFVector()
{
	TMap<int, FVector> Map;
	Map.Add(1, FVector(1.0f, 0.0f, 0.0f));
	Map.Add(2, FVector(0.0f, 1.0f, 0.0f));
	TArray<int> Keys;
	Map.GetKeys(Keys);
	return Keys.Num() == 2 && Keys.Contains(1) && Keys.Contains(2);
}

void MutateGetKeysListsPresentKeys(TMap<int, int>& Values)
{
	Values.Add(30, 300);
}

void MutateGetKeysListsPresentKeysBool(TMap<int, bool>& Values)
{
	Values.Add(3, true);
}

void MutateGetKeysListsPresentKeysFName(TMap<FName, int>& Values)
{
	Values.Add(FName("Blue"), 3);
}

void MutateGetKeysListsPresentKeysFString(TMap<FString, int>& Values)
{
	Values.Add("gamma", 300);
}

void MutateGetKeysListsPresentKeysFVector(TMap<int, FVector>& Values)
{
	Values.Add(3, FVector(0.0f, 0.0f, 1.0f));
}

bool ReadGetKeysListsPresentKeys(const TMap<int, int>& Values)
{
	TArray<int> Keys;
	Values.GetKeys(Keys);
	return Keys.Num() == 3 && Keys.Contains(10) && Keys.Contains(20) && Keys.Contains(30);
}

bool ReadGetKeysListsPresentKeysBool(const TMap<int, bool>& Values)
{
	TArray<int> Keys;
	Values.GetKeys(Keys);
	return Keys.Num() == 3 && Keys.Contains(1) && Keys.Contains(2) && Keys.Contains(3);
}

bool ReadGetKeysListsPresentKeysFName(const TMap<FName, int>& Values)
{
	TArray<FName> Keys;
	Values.GetKeys(Keys);
	return Keys.Num() == 3 && Keys.Contains(FName("Red")) && Keys.Contains(FName("Green")) && Keys.Contains(FName("Blue"));
}

bool ReadGetKeysListsPresentKeysFString(const TMap<FString, int>& Values)
{
	TArray<FString> Keys;
	Values.GetKeys(Keys);
	return Keys.Num() == 3 && Keys.Contains("alpha") && Keys.Contains("beta") && Keys.Contains("gamma");
}

bool ReadGetKeysListsPresentKeysFVector(const TMap<int, FVector>& Values)
{
	TArray<int> Keys;
	Values.GetKeys(Keys);
	return Keys.Num() == 3 && Keys.Contains(1) && Keys.Contains(2) && Keys.Contains(3);
}

bool Verify_GetKeysListsPresentKeys()
{
	if (!GetKeysListsPresentKeys()) return false;
	if (!GetKeysListsPresentKeysBool()) return false;
	if (!GetKeysListsPresentKeysFName()) return false;
	if (!GetKeysListsPresentKeysFString()) return false;
	if (!GetKeysListsPresentKeysFVector()) return false;
	TMap<int, int> Map_GetKeysListsPresentKeys;
	FillByGetKeysListsPresentKeys(Map_GetKeysListsPresentKeys);
	if (!ReadGetKeysListsPresentKeys(Map_GetKeysListsPresentKeys)) return false;
	MutateGetKeysListsPresentKeys(Map_GetKeysListsPresentKeys);
	TMap<int, bool> Map_GetKeysListsPresentKeysBool;
	FillByGetKeysListsPresentKeysBool(Map_GetKeysListsPresentKeysBool);
	if (!ReadGetKeysListsPresentKeysBool(Map_GetKeysListsPresentKeysBool)) return false;
	MutateGetKeysListsPresentKeysBool(Map_GetKeysListsPresentKeysBool);
	TMap<FName, int> Map_GetKeysListsPresentKeysFName;
	FillByGetKeysListsPresentKeysFName(Map_GetKeysListsPresentKeysFName);
	if (!ReadGetKeysListsPresentKeysFName(Map_GetKeysListsPresentKeysFName)) return false;
	MutateGetKeysListsPresentKeysFName(Map_GetKeysListsPresentKeysFName);
	TMap<FString, int> Map_GetKeysListsPresentKeysFString;
	FillByGetKeysListsPresentKeysFString(Map_GetKeysListsPresentKeysFString);
	if (!ReadGetKeysListsPresentKeysFString(Map_GetKeysListsPresentKeysFString)) return false;
	MutateGetKeysListsPresentKeysFString(Map_GetKeysListsPresentKeysFString);
	TMap<int, FVector> Map_GetKeysListsPresentKeysFVector;
	FillByGetKeysListsPresentKeysFVector(Map_GetKeysListsPresentKeysFVector);
	if (!ReadGetKeysListsPresentKeysFVector(Map_GetKeysListsPresentKeysFVector)) return false;
	MutateGetKeysListsPresentKeysFVector(Map_GetKeysListsPresentKeysFVector);
	return true;
}
/** @end */

/**
 * @begin GetValuesListsStoredValues
 * @summary GetValues collects all stored values across pure value types.
 */
void FillByGetValuesListsStoredValues(TMap<int, int>& Result)
{
	Result.Add(10, 100);
	Result.Add(20, 200);
	Result.Add(30, 300);
}

void FillByGetValuesListsStoredValuesBool(TMap<int, bool>& Result)
{
	Result.Add(1, true);
	Result.Add(2, false);
	Result.Add(3, true);
}

void FillByGetValuesListsStoredValuesFName(TMap<FName, int>& Result)
{
	Result.Add(FName("Red"), 1);
	Result.Add(FName("Green"), 2);
	Result.Add(FName("Blue"), 3);
}

void FillByGetValuesListsStoredValuesFString(TMap<FString, int>& Result)
{
	Result.Add("alpha", 100);
	Result.Add("beta", 200);
	Result.Add("gamma", 300);
}

void FillByGetValuesListsStoredValuesFVector(TMap<int, FVector>& Result)
{
	Result.Add(1, FVector(1.0f, 0.0f, 0.0f));
	Result.Add(2, FVector(0.0f, 1.0f, 0.0f));
	Result.Add(3, FVector(0.0f, 0.0f, 1.0f));
}

bool GetValuesListsStoredValues()
{
	TMap<FName, int32> Map;
	Map.Add(FName("Alpha"), 1);
	Map.Add(FName("Beta"), 2);
	TArray<int32> OutValues;
	OutValues.Add(-7);
	int Before = OutValues.Num();
	Map.GetValues(OutValues);
	int After = OutValues.Num();
	return After == Before + 2
		&& OutValues[After - 1] == -7
		&& OutValues.Contains(1)
		&& OutValues.Contains(2);
}

bool GetValuesListsStoredValuesBool()
{
	TMap<int, bool> Map;
	Map.Add(1, true);
	Map.Add(2, false);
	TArray<bool> Values;
	Map.GetValues(Values);
	return Values.Num() == 2 && Values.Contains(true) && Values.Contains(false);
}

bool GetValuesListsStoredValuesFName()
{
	TMap<FName, int> Map;
	Map.Add(FName("Red"), 1);
	Map.Add(FName("Green"), 2);
	TArray<int> Values;
	Map.GetValues(Values);
	return Values.Num() == 2 && Values.Contains(1) && Values.Contains(2);
}

bool GetValuesListsStoredValuesFString()
{
	TMap<FString, int> Map;
	Map.Add("alpha", 100);
	Map.Add("beta", 200);
	TArray<int> Values;
	Map.GetValues(Values);
	return Values.Num() == 2 && Values.Contains(100) && Values.Contains(200);
}

bool GetValuesListsStoredValuesFVector()
{
	TMap<int, FVector> Map;
	Map.Add(1, FVector(1.0f, 0.0f, 0.0f));
	Map.Add(2, FVector(0.0f, 1.0f, 0.0f));
	TArray<FVector> Values;
	Map.GetValues(Values);
	if (Values.Num() != 2)
	{
		return false;
	}
	bool bHasX = false;
	bool bHasY = false;
	for (FVector Value : Values)
	{
		if (Value.Equals(FVector(1.0f, 0.0f, 0.0f)))
		{
			bHasX = true;
		}
		if (Value.Equals(FVector(0.0f, 1.0f, 0.0f)))
		{
			bHasY = true;
		}
	}
	return bHasX && bHasY;
}

void MutateGetValuesListsStoredValues(TMap<int, int>& Values)
{
	Values.Add(30, 300);
}

void MutateGetValuesListsStoredValuesBool(TMap<int, bool>& Values)
{
	Values.Add(3, true);
}

void MutateGetValuesListsStoredValuesFName(TMap<FName, int>& Values)
{
	Values.Add(FName("Blue"), 3);
}

void MutateGetValuesListsStoredValuesFString(TMap<FString, int>& Values)
{
	Values.Add("gamma", 300);
}

void MutateGetValuesListsStoredValuesFVector(TMap<int, FVector>& Values)
{
	Values.Add(3, FVector(0.0f, 0.0f, 1.0f));
}

bool ReadGetValuesListsStoredValues(const TMap<int, int>& Values)
{
	TArray<int> OutValues;
	Values.GetValues(OutValues);
	return OutValues.Num() == 3 && OutValues.Contains(100) && OutValues.Contains(200) && OutValues.Contains(300);
}

bool ReadGetValuesListsStoredValuesBool(const TMap<int, bool>& Values)
{
	TArray<bool> OutValues;
	Values.GetValues(OutValues);
	return OutValues.Num() == 3 && OutValues.Contains(true) && OutValues.Contains(false);
}

bool ReadGetValuesListsStoredValuesFName(const TMap<FName, int>& Values)
{
	TArray<int> OutValues;
	Values.GetValues(OutValues);
	return OutValues.Num() == 3 && OutValues.Contains(1) && OutValues.Contains(2) && OutValues.Contains(3);
}

bool ReadGetValuesListsStoredValuesFString(const TMap<FString, int>& Values)
{
	TArray<int> OutValues;
	Values.GetValues(OutValues);
	return OutValues.Num() == 3 && OutValues.Contains(100) && OutValues.Contains(200) && OutValues.Contains(300);
}

bool ReadGetValuesListsStoredValuesFVector(const TMap<int, FVector>& Values)
{
	TArray<FVector> OutValues;
	Values.GetValues(OutValues);
	if (OutValues.Num() != 3)
	{
		return false;
	}
	bool bHasX = false;
	bool bHasY = false;
	bool bHasZ = false;
	for (FVector Value : OutValues)
	{
		if (Value.Equals(FVector(1.0f, 0.0f, 0.0f)))
		{
			bHasX = true;
		}
		if (Value.Equals(FVector(0.0f, 1.0f, 0.0f)))
		{
			bHasY = true;
		}
		if (Value.Equals(FVector(0.0f, 0.0f, 1.0f)))
		{
			bHasZ = true;
		}
	}
	return bHasX && bHasY && bHasZ;
}

bool Verify_GetValuesListsStoredValues()
{
	if (!GetValuesListsStoredValues()) return false;
	if (!GetValuesListsStoredValuesBool()) return false;
	if (!GetValuesListsStoredValuesFName()) return false;
	if (!GetValuesListsStoredValuesFString()) return false;
	if (!GetValuesListsStoredValuesFVector()) return false;
	TMap<int, int> Map_GetValuesListsStoredValues;
	FillByGetValuesListsStoredValues(Map_GetValuesListsStoredValues);
	if (!ReadGetValuesListsStoredValues(Map_GetValuesListsStoredValues)) return false;
	MutateGetValuesListsStoredValues(Map_GetValuesListsStoredValues);
	TMap<int, bool> Map_GetValuesListsStoredValuesBool;
	FillByGetValuesListsStoredValuesBool(Map_GetValuesListsStoredValuesBool);
	if (!ReadGetValuesListsStoredValuesBool(Map_GetValuesListsStoredValuesBool)) return false;
	MutateGetValuesListsStoredValuesBool(Map_GetValuesListsStoredValuesBool);
	TMap<FName, int> Map_GetValuesListsStoredValuesFName;
	FillByGetValuesListsStoredValuesFName(Map_GetValuesListsStoredValuesFName);
	if (!ReadGetValuesListsStoredValuesFName(Map_GetValuesListsStoredValuesFName)) return false;
	MutateGetValuesListsStoredValuesFName(Map_GetValuesListsStoredValuesFName);
	TMap<FString, int> Map_GetValuesListsStoredValuesFString;
	FillByGetValuesListsStoredValuesFString(Map_GetValuesListsStoredValuesFString);
	if (!ReadGetValuesListsStoredValuesFString(Map_GetValuesListsStoredValuesFString)) return false;
	MutateGetValuesListsStoredValuesFString(Map_GetValuesListsStoredValuesFString);
	TMap<int, FVector> Map_GetValuesListsStoredValuesFVector;
	FillByGetValuesListsStoredValuesFVector(Map_GetValuesListsStoredValuesFVector);
	if (!ReadGetValuesListsStoredValuesFVector(Map_GetValuesListsStoredValuesFVector)) return false;
	MutateGetValuesListsStoredValuesFVector(Map_GetValuesListsStoredValuesFVector);
	return true;
}
/** @end */

/**
 * @begin ForEachPair
 * @summary Range-based for loops iterate key-value pairs across pure value types.
 */
void FillByForEachPair(TMap<int, int>& Result)
{
	TMap<int, int> Source;
	Source.Add(10, 100);
	Source.Add(20, 200);
	Source.Add(30, 300);
	for (auto& __Pair : Source)
	{
		int Key = __Pair.Key;
		int Value = __Pair.Value;
		Result.Add(Key, Value);
	}
}

void FillByForEachPairBool(TMap<int, bool>& Result)
{
	TMap<int, bool> Source;
	Source.Add(1, true);
	Source.Add(2, false);
	Source.Add(3, true);
	for (auto& __Pair : Source)
	{
		int Key = __Pair.Key;
		bool Value = __Pair.Value;
		Result.Add(Key, Value);
	}
}

void FillByForEachPairFName(TMap<FName, int>& Result)
{
	TMap<FName, int> Source;
	Source.Add(FName("Red"), 1);
	Source.Add(FName("Green"), 2);
	Source.Add(FName("Blue"), 3);
	for (auto& __Pair : Source)
	{
		FName Key = __Pair.Key;
		int Value = __Pair.Value;
		Result.Add(Key, Value);
	}
}

void FillByForEachPairFString(TMap<FString, int>& Result)
{
	TMap<FString, int> Source;
	Source.Add("alpha", 100);
	Source.Add("beta", 200);
	Source.Add("gamma", 300);
	for (auto& __Pair : Source)
	{
		FString Key = __Pair.Key;
		int Value = __Pair.Value;
		Result.Add(Key, Value);
	}
}

void FillByForEachPairFVector(TMap<int, FVector>& Result)
{
	TMap<int, FVector> Source;
	Source.Add(1, FVector(1.0f, 0.0f, 0.0f));
	Source.Add(2, FVector(0.0f, 1.0f, 0.0f));
	Source.Add(3, FVector(0.0f, 0.0f, 1.0f));
	for (auto& __Pair : Source)
	{
		int Key = __Pair.Key;
		FVector Value = __Pair.Value;
		Result.Add(Key, Value);
	}
}

bool ForEachPair()
{
	TMap<FName, int32> Map;
	Map.Add(FName("Alpha"), 1);
	Map.Add(FName("Beta"), 2);
	int32 ValueSum = 0;
	for (auto& __ValPair : Map)
	{
		ValueSum += __ValPair.Value;
	}
	int32 PairCount = 0;
	int32 PairSum = 0;
	for (auto& __Pair : Map)
	{
		FName Key = __Pair.Key;
		int32 Value = __Pair.Value;
		PairCount += 1;
		PairSum += Value;
		if (Key != FName("Alpha") && Key != FName("Beta"))
		{
			PairCount = -1;
		}
	}
	return ValueSum == 3 && PairCount == 2 && PairSum == 3;
}

bool ForEachPairBool()
{
	TMap<int, bool> Map;
	Map.Add(1, true);
	Map.Add(2, false);
	int TrueCount = 0;
	for (auto& __ValPair : Map)
	{
		if (__ValPair.Value)
		{
			TrueCount += 1;
		}
	}
	int PairCount = 0;
	for (auto& __Pair : Map)
	{
		int Key = __Pair.Key;
		bool Value = __Pair.Value;
		PairCount += 1;
		if (Key != 1 && Key != 2)
		{
			PairCount = -1;
		}
	}
	return TrueCount == 1 && PairCount == 2;
}

bool ForEachPairFName()
{
	TMap<FName, int> Map;
	Map.Add(FName("Red"), 1);
	Map.Add(FName("Green"), 2);
	int ValueSum = 0;
	for (auto& __ValPair : Map)
	{
		ValueSum += __ValPair.Value;
	}
	int PairCount = 0;
	int PairSum = 0;
	for (auto& __Pair : Map)
	{
		FName Key = __Pair.Key;
		int Value = __Pair.Value;
		PairCount += 1;
		PairSum += Value;
		if (Key != FName("Red") && Key != FName("Green"))
		{
			PairCount = -1;
		}
	}
	return ValueSum == 3 && PairCount == 2 && PairSum == 3;
}

bool ForEachPairFString()
{
	TMap<FString, int> Map;
	Map.Add("alpha", 100);
	Map.Add("beta", 200);
	int ValueSum = 0;
	for (auto& __ValPair : Map)
	{
		ValueSum += __ValPair.Value;
	}
	int PairCount = 0;
	int PairSum = 0;
	for (auto& __Pair : Map)
	{
		FString Key = __Pair.Key;
		int Value = __Pair.Value;
		PairCount += 1;
		PairSum += Value;
		if (Key != "alpha" && Key != "beta")
		{
			PairCount = -1;
		}
	}
	return ValueSum == 300 && PairCount == 2 && PairSum == 300;
}

bool ForEachPairFVector()
{
	TMap<int, FVector> Map;
	Map.Add(1, FVector(1.0f, 0.0f, 0.0f));
	Map.Add(2, FVector(0.0f, 1.0f, 0.0f));
	int ValueCount = 0;
	for (auto& __ValPair : Map)
	{
		FVector Value = __ValPair.Value;
		if (Value.Equals(FVector(1.0f, 0.0f, 0.0f)) || Value.Equals(FVector(0.0f, 1.0f, 0.0f)))
		{
			ValueCount += 1;
		}
	}
	int PairCount = 0;
	for (auto& __Pair : Map)
	{
		int Key = __Pair.Key;
		FVector Value = __Pair.Value;
		PairCount += 1;
		if (Key != 1 && Key != 2)
		{
			PairCount = -1;
		}
	}
	return ValueCount == 2 && PairCount == 2;
}

int ForEachPairUnsupported()
{
	TMap<int, int> Map;
	Map.Add(1, 10);

	int Sum = 0;
	for (auto& Pair : Map)
	{
		Sum += Pair.Key + Pair.Value;
	}
	return Sum;
}

void MutateForEachPair(TMap<int, int>& Values)
{
	for (auto& __Pair : Values)
	{
		int Key = __Pair.Key;
		int Value = __Pair.Value;
		Values[Key] = Value * 2;
	}
}

void MutateForEachPairBool(TMap<int, bool>& Values)
{
	for (auto& __Pair : Values)
	{
		int Key = __Pair.Key;
		bool Value = __Pair.Value;
		Values[Key] = !Value;
	}
}

void MutateForEachPairFName(TMap<FName, int>& Values)
{
	for (auto& __Pair : Values)
	{
		FName Key = __Pair.Key;
		int Value = __Pair.Value;
		Values[Key] = Value * 2;
	}
}

void MutateForEachPairFString(TMap<FString, int>& Values)
{
	for (auto& __Pair : Values)
	{
		FString Key = __Pair.Key;
		int Value = __Pair.Value;
		Values[Key] = Value * 2;
	}
}

void MutateForEachPairFVector(TMap<int, FVector>& Values)
{
	for (auto& __Pair : Values)
	{
		int Key = __Pair.Key;
		FVector Value = __Pair.Value;
		Values[Key] = Value * 2.0f;
	}
}

bool ReadForEachPair(const TMap<int, int>& Values)
{
	int Count = 0;
	int Sum = 0;
	for (const auto& __Pair : Values)
	{
		int Key = __Pair.Key;
		int Value = __Pair.Value;
		if (!Values.Contains(Key) || Values[Key] != Value)
		{
			return false;
		}
		Count += 1;
		Sum += Value;
	}
	return Count == 3 && Sum == 600;
}

bool ReadForEachPairBool(const TMap<int, bool>& Values)
{
	int Count = 0;
	for (const auto& __Pair : Values)
	{
		int Key = __Pair.Key;
		bool Value = __Pair.Value;
		if (!Values.Contains(Key) || Values[Key] != Value)
		{
			return false;
		}
		Count += 1;
	}
	return Count == 3;
}

bool ReadForEachPairFName(const TMap<FName, int>& Values)
{
	int Count = 0;
	int Sum = 0;
	for (const auto& __Pair : Values)
	{
		FName Key = __Pair.Key;
		int Value = __Pair.Value;
		if (!Values.Contains(Key) || Values[Key] != Value)
		{
			return false;
		}
		Count += 1;
		Sum += Value;
	}
	return Count == 3 && Sum == 6;
}

bool ReadForEachPairFString(const TMap<FString, int>& Values)
{
	int Count = 0;
	int Sum = 0;
	for (const auto& __Pair : Values)
	{
		FString Key = __Pair.Key;
		int Value = __Pair.Value;
		if (!Values.Contains(Key) || Values[Key] != Value)
		{
			return false;
		}
		Count += 1;
		Sum += Value;
	}
	return Count == 3 && Sum == 600;
}

bool ReadForEachPairFVector(const TMap<int, FVector>& Values)
{
	int Count = 0;
	for (const auto& __Pair : Values)
	{
		int Key = __Pair.Key;
		FVector Value = __Pair.Value;
		if (!Values.Contains(Key) || !Values[Key].Equals(Value))
		{
			return false;
		}
		Count += 1;
	}
	return Count == 3;
}

bool Verify_ForEachPair()
{
	if (!ForEachPair()) return false;
	if (!ForEachPairBool()) return false;
	if (!ForEachPairFName()) return false;
	if (!ForEachPairFString()) return false;
	if (!ForEachPairFVector()) return false;
	if (ForEachPairUnsupported() != 11) return false;
	TMap<int, int> Map_ForEachPair;
	FillByForEachPair(Map_ForEachPair);
	if (!ReadForEachPair(Map_ForEachPair)) return false;
	MutateForEachPair(Map_ForEachPair);
	TMap<int, bool> Map_ForEachPairBool;
	FillByForEachPairBool(Map_ForEachPairBool);
	if (!ReadForEachPairBool(Map_ForEachPairBool)) return false;
	MutateForEachPairBool(Map_ForEachPairBool);
	TMap<FName, int> Map_ForEachPairFName;
	FillByForEachPairFName(Map_ForEachPairFName);
	if (!ReadForEachPairFName(Map_ForEachPairFName)) return false;
	MutateForEachPairFName(Map_ForEachPairFName);
	TMap<FString, int> Map_ForEachPairFString;
	FillByForEachPairFString(Map_ForEachPairFString);
	if (!ReadForEachPairFString(Map_ForEachPairFString)) return false;
	MutateForEachPairFString(Map_ForEachPairFString);
	TMap<int, FVector> Map_ForEachPairFVector;
	FillByForEachPairFVector(Map_ForEachPairFVector);
	if (!ReadForEachPairFVector(Map_ForEachPairFVector)) return false;
	MutateForEachPairFVector(Map_ForEachPairFVector);
	return true;
}
/** @end */

/**
 * @begin IteratorOperations
 * @summary Mutable and const TMap iterators traverse, read, mutate, and remove entries.
 */
bool ConstIteratorPopulated()
{
	TMap<FName, int32> Map;
	Map.Add(FName("Alpha"), 1);
	const TMap<FName, int32> ConstMap = Map;
	TMapConstIterator<FName, int32> It = ConstMap.Iterator();
	return It.CanProceed;
}

bool CopyConstructedConstIterator()
{
	TMap<FName, int32> Map;
	Map.Add(FName("Alpha"), 1);
	const TMap<FName, int32> ConstMap = Map;
	TMapConstIterator<FName, int32> Other = ConstMap.Iterator();
	TMapConstIterator<FName, int32> It(Other);
	TMap<FName, int32> Empty;
	const TMap<FName, int32> ConstEmpty = Empty;
	TMapConstIterator<FName, int32> EmptyIt = ConstEmpty.Iterator();
	return It.CanProceed && !EmptyIt.CanProceed;
}

bool CopyConstructedMutableIterator()
{
	TMap<FName, int32> Map;
	Map.Add(FName("Alpha"), 1);
	TMapIterator<FName, int32> Other = Map.Iterator();
	TMapIterator<FName, int32> It(Other);
	return It.CanProceed && Other.CanProceed;
}

bool EmptyMutableIteratorCannotProceed()
{
	TMap<FName, int32> Empty;
	TMapIterator<FName, int32> EmptyIt = Empty.Iterator();
	return !EmptyIt.CanProceed;
}

bool GetKeyReturnsMatchingKey()
{
	TMap<FName, int32> Map;
	Map.Add(FName("Alpha"), 1);
	TMapIterator<FName, int32> It = Map.Iterator();
	It.Proceed();
	const TMap<FName, int32> ConstMap = Map;
	TMapConstIterator<FName, int32> ConstIt = ConstMap.Iterator();
	ConstIt.Proceed();
	return It.GetKey() == FName("Alpha") && ConstIt.GetKey() == FName("Alpha");
}

bool GetValueReturnsStoredValue()
{
	TMap<FName, int32> Map;
	Map.Add(FName("Alpha"), 1);
	TMapIterator<FName, int32> It = Map.Iterator();
	It.Proceed();
	int32& Value = It.GetValue();
	bool bValueIsOne = Value == 1;
	Value = 8;
	const TMap<FName, int32> ConstMap = Map;
	TMapConstIterator<FName, int32> ConstIt = ConstMap.Iterator();
	ConstIt.Proceed();
	return bValueIsOne && Map[FName("Alpha")] == 8 && ConstIt.GetValue() == 8;
}

bool IteratorProceed()
{
	TMap<FName, int32> Map;
	Map.Add(FName("Alpha"), 1);
	Map.Add(FName("Beta"), 2);
	TMapIterator<FName, int32> It = Map.Iterator();
	bool bCanEnter = It.CanProceed;
	TMapIterator<FName, int32>& Alias = It.Proceed();
	const FName& Key = Alias.GetKey();
	int32& Value = Alias.GetValue();
	int32 Before = Value;
	Value = Before + 10;
	bool bAliasWroteThrough = Map[Key] == Before + 10;
	if (Alias.CanProceed)
	{
		Alias.Proceed();
	}
	const TMap<FName, int32> ConstMap = Map;
	TMapConstIterator<FName, int32> ConstIt = ConstMap.Iterator();
	TMapConstIterator<FName, int32>& ConstAlias = ConstIt.Proceed();
	const FName& ConstKey = ConstAlias.GetKey();
	const int32& ConstValue = ConstAlias.GetValue();
	return bCanEnter && Map.Contains(Key) && bAliasWroteThrough
		&& ConstMap.Contains(ConstKey) && ConstValue == ConstMap[ConstKey];
}

bool IteratorWalk()
{
	TMap<FName, int32> Empty;
	TMapIterator<FName, int32> EmptyIt = Empty.Iterator();
	TMap<FName, int32> Map;
	Map.Add(FName("Alpha"), 1);
	TMapIterator<FName, int32> It = Map.Iterator();
	const TMap<FName, int32> ConstMap = Map;
	TMapConstIterator<FName, int32> ConstIt = ConstMap.Iterator();
	return !EmptyIt.CanProceed && It.CanProceed && ConstIt.CanProceed;
}

bool MutableIteratorPopulated()
{
	TMap<FName, int32> Map;
	Map.Add(FName("Alpha"), 1);
	TMapIterator<FName, int32> It = Map.Iterator();
	return It.CanProceed;
}

bool RemoveCurrent()
{
	TMap<FName, int32> Map;
	Map.Add(FName("Alpha"), 1);
	Map.Add(FName("Beta"), 2);
	TMapIterator<FName, int32> It = Map.Iterator();
	It.Proceed();
	FName RemovedKey = It.GetKey();
	It.RemoveCurrent();
	return Map.Num() == 1 && !Map.Contains(RemovedKey);
}

bool SetValueOverwritesPair()
{
	TMap<FName, int32> Map;
	Map.Add(FName("Alpha"), 1);
	TMapIterator<FName, int32> It = Map.Iterator();
	It.Proceed();
	It.SetValue(8);
	return Map[FName("Alpha")] == 8 && It.GetValue() == 8;
}

bool Verify_IteratorOperations()
{
	if (!ConstIteratorPopulated()) return false;
	if (!CopyConstructedConstIterator()) return false;
	if (!CopyConstructedMutableIterator()) return false;
	if (!EmptyMutableIteratorCannotProceed()) return false;
	if (!GetKeyReturnsMatchingKey()) return false;
	if (!GetValueReturnsStoredValue()) return false;
	if (!IteratorProceed()) return false;
	if (!IteratorWalk()) return false;
	if (!MutableIteratorPopulated()) return false;
	if (!RemoveCurrent()) return false;
	if (!SetValueOverwritesPair()) return false;
	return true;
}
/** @end */
