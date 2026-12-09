/**
 * @summary UObject, UPROPERTY, USTRUCT, Actor reference, and promoted nested-container TMap tests.
 * @topic Containers, TMap, GameHost, Positive, UObject, IsolatedEngine
 */

/**
 * @begin UObjectAddAndQuery
 * @summary TMap<int, UObject> Add, Contains, Find, FindOrAdd, indexing, and Num operations.
 */
UCLASS()
class UTMapTestItem_1 : UObject
{
}

bool AddOverwriteReplacesValueUObject()
{
	TMap<int, UObject> Map;
	UObject First = NewObject(GetTransientPackage(), UTMapTestItem_1::StaticClass(), FName("AddOverwrite_First"), true);
	UObject Second = NewObject(GetTransientPackage(), UTMapTestItem_1::StaticClass(), FName("AddOverwrite_Second"), true);
	if (First == nullptr || Second == nullptr || First == Second)
	{
		return false;
	}
	Map.Add(10, First);
	if (Map.Num() != 1 || Map[10] != First)
	{
		return false;
	}

	Map.Add(10, Second);
	return Map.Num() == 1 && Map.Contains(10) && Map[10] == Second;
}

bool AddPairInsertsKeyValueUObject()
{
	TMap<int, UObject> Map;
	UObject First = NewObject(GetTransientPackage(), UTMapTestItem_1::StaticClass(), FName("AddPair_First"), true);
	UObject Second = NewObject(GetTransientPackage(), UTMapTestItem_1::StaticClass(), FName("AddPair_Second"), true);
	if (First == nullptr || Second == nullptr || First == Second)
	{
		return false;
	}
	Map.Add(10, First);
	Map.Add(20, Second);
	return Map.Num() == 2 && Map[10] == First && Map[20] == Second && Map.Contains(20);
}

bool ContainsKeyUObject()
{
	TMap<int, UObject> Map;
	UObject First = NewObject(GetTransientPackage(), UTMapTestItem_1::StaticClass(), FName("TMapContains_First"), true);
	if (First == nullptr)
	{
		return false;
	}
	Map.Add(10, First);
	Map.Add(20, First);
	return Map.Contains(10) && Map.Contains(20);
}

bool ContainsKeyUObjectIn(const TMap<int, UObject>& Values)
{
	return Values.Contains(10) && Values.Contains(20) && Values.Contains(30);
}

void FillByAddOverwriteReplacesValueUObject(TMap<int, UObject>& Result)
{
	Result.Add(10, NewObject(GetTransientPackage(), UTMapTestItem_1::StaticClass(), FName("AddOverwrite_Fill_0"), true));
	Result.Add(10, NewObject(GetTransientPackage(), UTMapTestItem_1::StaticClass(), FName("AddOverwrite_Fill_1"), true));
}

void FillByAddPairInsertsKeyValueUObject(TMap<int, UObject>& Result)
{
	Result.Add(10, NewObject(GetTransientPackage(), UTMapTestItem_1::StaticClass(), FName("AddPair_Fill_0"), true));
	Result.Add(20, NewObject(GetTransientPackage(), UTMapTestItem_1::StaticClass(), FName("AddPair_Fill_1"), true));
	Result.Add(30, NewObject(GetTransientPackage(), UTMapTestItem_1::StaticClass(), FName("AddPair_Fill_2"), true));
}

void FillByContainsKeyUObject(TMap<int, UObject>& Result)
{
	Result.Add(10, NewObject(GetTransientPackage(), UTMapTestItem_1::StaticClass(), FName("Contains_Fill_0"), true));
	Result.Add(20, NewObject(GetTransientPackage(), UTMapTestItem_1::StaticClass(), FName("Contains_Fill_1"), true));
	Result.Add(30, NewObject(GetTransientPackage(), UTMapTestItem_1::StaticClass(), FName("Contains_Fill_2"), true));
}

void FillByFindOrAddInsertsUObject(TMap<int, UObject>& Result)
{
	Result.FindOrAdd(10) = NewObject(GetTransientPackage(), UTMapTestItem_1::StaticClass(), FName("FindOrAddInserts_Fill_0"), true);
	Result.FindOrAdd(20) = NewObject(GetTransientPackage(), UTMapTestItem_1::StaticClass(), FName("FindOrAddInserts_Fill_1"), true);
	Result.FindOrAdd(30) = NewObject(GetTransientPackage(), UTMapTestItem_1::StaticClass(), FName("FindOrAddInserts_Fill_2"), true);
}

void FillByFindOrAddReturnsExistingUObject(TMap<int, UObject>& Result)
{
	UObject First = NewObject(GetTransientPackage(), UTMapTestItem_1::StaticClass(), FName("FindOrAddExisting_Fill_0"), true);
	UObject Second = NewObject(GetTransientPackage(), UTMapTestItem_1::StaticClass(), FName("FindOrAddExisting_Fill_1"), true);
	Result.FindOrAdd(10, First);
	Result.FindOrAdd(10, Second);
}

void FillByFindValueReturnsStoredValueUObject(TMap<int, UObject>& Result)
{
	Result.Add(10, NewObject(GetTransientPackage(), UTMapTestItem_1::StaticClass(), FName("FindValue_Fill_0"), true));
	Result.Add(20, NewObject(GetTransientPackage(), UTMapTestItem_1::StaticClass(), FName("FindValue_Fill_1"), true));
	Result.Add(30, NewObject(GetTransientPackage(), UTMapTestItem_1::StaticClass(), FName("FindValue_Fill_2"), true));
}

void FillByIndexAccessUObject(TMap<int, UObject>& Result)
{
	Result.Add(10, NewObject(GetTransientPackage(), UTMapTestItem_1::StaticClass(), FName("Index_Fill_0"), true));
	Result.Add(20, NewObject(GetTransientPackage(), UTMapTestItem_1::StaticClass(), FName("Index_Fill_1"), true));
	Result.Add(30, NewObject(GetTransientPackage(), UTMapTestItem_1::StaticClass(), FName("Index_Fill_2"), true));
}

void FillByNumCountsPairsUObject(TMap<int, UObject>& Result)
{
	Result.Add(10, NewObject(GetTransientPackage(), UTMapTestItem_1::StaticClass(), FName("Num_Fill_0"), true));
	Result.Add(20, NewObject(GetTransientPackage(), UTMapTestItem_1::StaticClass(), FName("Num_Fill_1"), true));
	Result.Add(30, NewObject(GetTransientPackage(), UTMapTestItem_1::StaticClass(), FName("Num_Fill_2"), true));
}

bool FindOrAddInsertsUObject()
{
	TMap<int, UObject> Map;
	UObject Probe = NewObject(GetTransientPackage(), UTMapTestItem_1::StaticClass(), FName("FindOrAddInserts_Probe"), true);
	UObject Added = Map.FindOrAdd(20);
	return Probe != nullptr && Added == nullptr && Map.Num() == 1 && Map.Contains(20) && Map[20] == nullptr;
}

bool FindOrAddReturnsExistingUObject()
{
	TMap<int, UObject> Map;
	UObject First = NewObject(GetTransientPackage(), UTMapTestItem_1::StaticClass(), FName("FindOrAddExisting_First"), true);
	UObject Second = NewObject(GetTransientPackage(), UTMapTestItem_1::StaticClass(), FName("FindOrAddExisting_Second"), true);
	if (First == nullptr || Second == nullptr || First == Second)
	{
		return false;
	}
	UObject& WithDefault = Map.FindOrAdd(10, First);
	UObject& Existing = Map.FindOrAdd(10, Second);
	return WithDefault == First && Map[10] == First && Existing == First;
}

bool FindValueReturnsStoredValueUObject()
{
	TMap<int, UObject> Map;
	UObject First = NewObject(GetTransientPackage(), UTMapTestItem_1::StaticClass(), FName("FindValue_First"), true);
	if (First == nullptr)
	{
		return false;
	}
	Map.Add(10, First);
	UObject Found = nullptr;
	bool bFound = Map.Find(10, Found);
	return bFound && Found == First;
}

bool IndexAccessUObject()
{
	TMap<int, UObject> Map;
	UObject First = NewObject(GetTransientPackage(), UTMapTestItem_1::StaticClass(), FName("TMapIndex_First"), true);
	UObject Second = NewObject(GetTransientPackage(), UTMapTestItem_1::StaticClass(), FName("TMapIndex_Second"), true);
	if (First == nullptr || Second == nullptr || First == Second)
	{
		return false;
	}
	Map.Add(10, First);
	if (Map[10] != First)
	{
		return false;
	}
	Map[10] = Second;
	return Map[10] == Second && Map.Num() == 1;
}

bool IndexAccessUObjectIn(const TMap<int, UObject>& Values)
{
	return Values.Num() == 3 && Values[10] != nullptr && Values[20] != nullptr && Values[30] != nullptr;
}

void MutateAddOverwriteReplacesValueUObject(TMap<int, UObject>& Values)
{
	Values.Add(10, NewObject(GetTransientPackage(), UTMapTestItem_1::StaticClass(), FName("AddOverwrite_Mutate"), true));
}

void MutateAddPairInsertsKeyValueUObject(TMap<int, UObject>& Values)
{
	Values.Add(30, NewObject(GetTransientPackage(), UTMapTestItem_1::StaticClass(), FName("AddPair_Mutate"), true));
}

void MutateContainsKeyUObject(TMap<int, UObject>& Values)
{
	Values.Add(30, NewObject(GetTransientPackage(), UTMapTestItem_1::StaticClass(), FName("Contains_Mutate"), true));
}

void MutateFindOrAddInsertsUObject(TMap<int, UObject>& Values)
{
	Values.FindOrAdd(30) = NewObject(GetTransientPackage(), UTMapTestItem_1::StaticClass(), FName("FindOrAddInserts_Mutate"), true);
}

void MutateFindOrAddReturnsExistingUObject(TMap<int, UObject>& Values)
{
	Values.FindOrAdd(10, NewObject(GetTransientPackage(), UTMapTestItem_1::StaticClass(), FName("FindOrAddExisting_Mutate"), true));
}

void MutateFindValueReturnsStoredValueUObject(TMap<int, UObject>& Values)
{
	Values.Add(30, NewObject(GetTransientPackage(), UTMapTestItem_1::StaticClass(), FName("FindValue_Mutate"), true));
}

void MutateIndexAccessUObject(TMap<int, UObject>& Values)
{
	Values[10] = NewObject(GetTransientPackage(), UTMapTestItem_1::StaticClass(), FName("Index_Mutate"), true);
}

void MutateNumCountsPairsUObject(TMap<int, UObject>& Values)
{
	Values.Add(30, NewObject(GetTransientPackage(), UTMapTestItem_1::StaticClass(), FName("Num_Mutate"), true));
}

bool NumCountsPairsUObject()
{
	TMap<int, UObject> Map;
	UObject First = NewObject(GetTransientPackage(), UTMapTestItem_1::StaticClass(), FName("TMapNum_First"), true);
	if (Map.Num() != 0 || First == nullptr)
	{
		return false;
	}
	Map.Add(10, First);
	Map.Add(20, First);
	Map.Add(10, First);
	return Map.Num() == 2;
}

bool NumCountsPairsUObjectIn(const TMap<int, UObject>& Values)
{
	return Values.Num() == 3;
}

bool ReadAddOverwriteReplacesValueUObject(const TMap<int, UObject>& Values)
{
	return Values.Num() == 1 && Values.Contains(10) && Values[10] != nullptr;
}

bool ReadAddPairInsertsKeyValueUObject(const TMap<int, UObject>& Values)
{
	return Values.Num() == 3
		&& Values.Contains(10) && Values.Contains(20) && Values.Contains(30)
		&& Values[10] != nullptr && Values[20] != nullptr && Values[30] != nullptr;
}

bool ReadFindOrAddInsertsUObject(const TMap<int, UObject>& Values)
{
	return Values.Num() == 3 && Values.Contains(10) && Values.Contains(20) && Values.Contains(30);
}

bool ReadFindOrAddReturnsExistingUObject(const TMap<int, UObject>& Values)
{
	return Values.Num() == 1 && Values.Contains(10) && Values[10] != nullptr;
}

bool ReadFindValueReturnsStoredValueUObject(const TMap<int, UObject>& Values)
{
	UObject Found = nullptr;
	return Values.Find(10, Found) && Found != nullptr && !Values.Find(99, Found);
}

bool Verify_UObjectAddAndQuery()
{
	if (!AddOverwriteReplacesValueUObject()) return false;
	if (!AddPairInsertsKeyValueUObject()) return false;
	if (!ContainsKeyUObject()) return false;
	if (!FindOrAddInsertsUObject()) return false;
	if (!FindOrAddReturnsExistingUObject()) return false;
	if (!FindValueReturnsStoredValueUObject()) return false;
	if (!IndexAccessUObject()) return false;
	if (!NumCountsPairsUObject()) return false;
	TMap<int, UObject> Map_AddOverwriteReplacesValueUObject;
	FillByAddOverwriteReplacesValueUObject(Map_AddOverwriteReplacesValueUObject);
	if (!ReadAddOverwriteReplacesValueUObject(Map_AddOverwriteReplacesValueUObject)) return false;
	MutateAddOverwriteReplacesValueUObject(Map_AddOverwriteReplacesValueUObject);
	TMap<int, UObject> Map_AddPairInsertsKeyValueUObject;
	FillByAddPairInsertsKeyValueUObject(Map_AddPairInsertsKeyValueUObject);
	if (!ReadAddPairInsertsKeyValueUObject(Map_AddPairInsertsKeyValueUObject)) return false;
	MutateAddPairInsertsKeyValueUObject(Map_AddPairInsertsKeyValueUObject);
	TMap<int, UObject> Map_ContainsKeyUObject;
	FillByContainsKeyUObject(Map_ContainsKeyUObject);
	if (!ContainsKeyUObjectIn(Map_ContainsKeyUObject)) return false;
	MutateContainsKeyUObject(Map_ContainsKeyUObject);
	TMap<int, UObject> Map_FindOrAddInsertsUObject;
	FillByFindOrAddInsertsUObject(Map_FindOrAddInsertsUObject);
	if (!ReadFindOrAddInsertsUObject(Map_FindOrAddInsertsUObject)) return false;
	MutateFindOrAddInsertsUObject(Map_FindOrAddInsertsUObject);
	TMap<int, UObject> Map_FindOrAddReturnsExistingUObject;
	FillByFindOrAddReturnsExistingUObject(Map_FindOrAddReturnsExistingUObject);
	if (!ReadFindOrAddReturnsExistingUObject(Map_FindOrAddReturnsExistingUObject)) return false;
	MutateFindOrAddReturnsExistingUObject(Map_FindOrAddReturnsExistingUObject);
	TMap<int, UObject> Map_FindValueReturnsStoredValueUObject;
	FillByFindValueReturnsStoredValueUObject(Map_FindValueReturnsStoredValueUObject);
	if (!ReadFindValueReturnsStoredValueUObject(Map_FindValueReturnsStoredValueUObject)) return false;
	MutateFindValueReturnsStoredValueUObject(Map_FindValueReturnsStoredValueUObject);
	TMap<int, UObject> Map_IndexAccessUObject;
	FillByIndexAccessUObject(Map_IndexAccessUObject);
	if (!IndexAccessUObjectIn(Map_IndexAccessUObject)) return false;
	MutateIndexAccessUObject(Map_IndexAccessUObject);
	TMap<int, UObject> Map_NumCountsPairsUObject;
	FillByNumCountsPairsUObject(Map_NumCountsPairsUObject);
	if (!NumCountsPairsUObjectIn(Map_NumCountsPairsUObject)) return false;
	MutateNumCountsPairsUObject(Map_NumCountsPairsUObject);
	return true;
}
/** @end */

/**
 * @begin UObjectRemoveAndReset
 * @summary TMap<int, UObject> Remove, RemoveAndCopyValue, Empty, and Reset operations.
 */
UCLASS()
class UTMapTestItem_2 : UObject
{
}

bool EmptyClearsNumUObject()
{
	TMap<int, UObject> Map;
	UObject First = NewObject(GetTransientPackage(), UTMapTestItem_2::StaticClass(), FName("EmptyClears_First"), true);
	if (First == nullptr)
	{
		return false;
	}
	Map.Add(10, First);
	Map.Empty();
	bool bDefaultEmpty = Map.IsEmpty();
	Map.Add(10, First);
	Map.Empty(4);
	return bDefaultEmpty && Map.IsEmpty() && Map.Num() == 0;
}

void FillByEmptyClearsNumUObject(TMap<int, UObject>& Result)
{
	Result.Add(10, NewObject(GetTransientPackage(), UTMapTestItem_2::StaticClass(), FName("EmptyClears_Fill_0"), true));
	Result.Add(20, NewObject(GetTransientPackage(), UTMapTestItem_2::StaticClass(), FName("EmptyClears_Fill_1"), true));
	Result.Add(30, NewObject(GetTransientPackage(), UTMapTestItem_2::StaticClass(), FName("EmptyClears_Fill_2"), true));
	Result.Empty();
}

void FillByRemoveAndCopyValueUObject(TMap<int, UObject>& Result)
{
	UObject OutValue = nullptr;
	Result.Add(10, NewObject(GetTransientPackage(), UTMapTestItem_2::StaticClass(), FName("RemoveAndCopy_Fill"), true));
	Result.RemoveAndCopyValue(10, OutValue);
}

void FillByRemoveKeyDropsPairUObject(TMap<int, UObject>& Result)
{
	Result.Add(10, NewObject(GetTransientPackage(), UTMapTestItem_2::StaticClass(), FName("RemoveKey_Fill_0"), true));
	Result.Add(20, NewObject(GetTransientPackage(), UTMapTestItem_2::StaticClass(), FName("RemoveKey_Fill_1"), true));
	Result.Add(30, NewObject(GetTransientPackage(), UTMapTestItem_2::StaticClass(), FName("RemoveKey_Fill_2"), true));
	Result.Remove(20);
}

void FillByResetClearsNumUObject(TMap<int, UObject>& Result)
{
	Result.Add(10, NewObject(GetTransientPackage(), UTMapTestItem_2::StaticClass(), FName("ResetClears_Fill_0"), true));
	Result.Add(20, NewObject(GetTransientPackage(), UTMapTestItem_2::StaticClass(), FName("ResetClears_Fill_1"), true));
	Result.Add(30, NewObject(GetTransientPackage(), UTMapTestItem_2::StaticClass(), FName("ResetClears_Fill_2"), true));
	Result.Reset();
}

void MutateEmptyClearsNumUObject(TMap<int, UObject>& Values)
{
	Values.Empty();
}

void MutateRemoveAndCopyValueUObject(TMap<int, UObject>& Values)
{
	UObject OutValue = nullptr;
	Values.RemoveAndCopyValue(10, OutValue);
}

void MutateRemoveKeyDropsPairUObject(TMap<int, UObject>& Values)
{
	Values.Remove(20);
}

void MutateResetClearsNumUObject(TMap<int, UObject>& Values)
{
	Values.Reset();
}

bool ReadEmptyClearsNumUObject(const TMap<int, UObject>& Values)
{
	return Values.IsEmpty() && Values.Num() == 0;
}

bool ReadRemoveAndCopyValueUObject(const TMap<int, UObject>& Values)
{
	return Values.IsEmpty() && Values.Num() == 0;
}

bool ReadRemoveKeyDropsPairUObject(const TMap<int, UObject>& Values)
{
	return Values.Num() == 2 && Values.Contains(10) && Values.Contains(30) && !Values.Contains(20);
}

bool ReadResetClearsNumUObject(const TMap<int, UObject>& Values)
{
	return Values.Num() == 0 && Values.IsEmpty();
}

bool RemoveAndCopyValueUObject()
{
	TMap<int, UObject> Map;
	UObject First = NewObject(GetTransientPackage(), UTMapTestItem_2::StaticClass(), FName("RemoveAndCopy_First"), true);
	if (First == nullptr)
	{
		return false;
	}
	Map.Add(10, First);
	UObject OutValue = nullptr;
	bool bRemoved = Map.RemoveAndCopyValue(10, OutValue);
	UObject MissingOut = nullptr;
	bool bMissing = Map.RemoveAndCopyValue(10, MissingOut);
	return bRemoved && OutValue == First && !bMissing && MissingOut == nullptr && Map.IsEmpty();
}

bool RemoveKeyDropsPairUObject()
{
	TMap<int, UObject> Map;
	UObject First = NewObject(GetTransientPackage(), UTMapTestItem_2::StaticClass(), FName("RemoveKey_First"), true);
	UObject Second = NewObject(GetTransientPackage(), UTMapTestItem_2::StaticClass(), FName("RemoveKey_Second"), true);
	if (First == nullptr || Second == nullptr)
	{
		return false;
	}
	Map.Add(10, First);
	Map.Add(20, Second);
	bool bRemoved = Map.Remove(10);
	bool bMissing = Map.Remove(99);
	return bRemoved && !bMissing && Map.Num() == 1 && Map.Contains(20) && !Map.Contains(10);
}

bool ResetClearsNumUObject()
{
	TMap<int, UObject> Map;
	UObject First = NewObject(GetTransientPackage(), UTMapTestItem_2::StaticClass(), FName("ResetClears_First"), true);
	if (First == nullptr)
	{
		return false;
	}
	Map.Add(10, First);
	Map.Reset();
	return Map.IsEmpty() && Map.Num() == 0;
}

bool Verify_UObjectRemoveAndReset()
{
	if (!EmptyClearsNumUObject()) return false;
	if (!RemoveAndCopyValueUObject()) return false;
	if (!RemoveKeyDropsPairUObject()) return false;
	if (!ResetClearsNumUObject()) return false;
	TMap<int, UObject> Map_EmptyClearsNumUObject;
	FillByEmptyClearsNumUObject(Map_EmptyClearsNumUObject);
	if (!ReadEmptyClearsNumUObject(Map_EmptyClearsNumUObject)) return false;
	MutateEmptyClearsNumUObject(Map_EmptyClearsNumUObject);
	TMap<int, UObject> Map_RemoveAndCopyValueUObject;
	FillByRemoveAndCopyValueUObject(Map_RemoveAndCopyValueUObject);
	if (!ReadRemoveAndCopyValueUObject(Map_RemoveAndCopyValueUObject)) return false;
	MutateRemoveAndCopyValueUObject(Map_RemoveAndCopyValueUObject);
	TMap<int, UObject> Map_RemoveKeyDropsPairUObject;
	FillByRemoveKeyDropsPairUObject(Map_RemoveKeyDropsPairUObject);
	if (!ReadRemoveKeyDropsPairUObject(Map_RemoveKeyDropsPairUObject)) return false;
	MutateRemoveKeyDropsPairUObject(Map_RemoveKeyDropsPairUObject);
	TMap<int, UObject> Map_ResetClearsNumUObject;
	FillByResetClearsNumUObject(Map_ResetClearsNumUObject);
	if (!ReadResetClearsNumUObject(Map_ResetClearsNumUObject)) return false;
	MutateResetClearsNumUObject(Map_ResetClearsNumUObject);
	return true;
}
/** @end */

/**
 * @begin UObjectKeysValuesCopyAndIterators
 * @summary TMap<int, UObject> construction, CopyAssign, GetKeys, GetValues, and foreach.
 */
UCLASS()
class UTMapTestItem_3 : UObject
{
}

bool CopyAssignUObject()
{
	TMap<int, UObject> Other;
	UObject First = NewObject(GetTransientPackage(), UTMapTestItem_3::StaticClass(), FName("CopyAssign_First"), true);
	UObject Second = NewObject(GetTransientPackage(), UTMapTestItem_3::StaticClass(), FName("CopyAssign_Second"), true);
	if (First == nullptr || Second == nullptr || First == Second)
	{
		return false;
	}
	Other.Add(10, First);
	TMap<int, UObject> Map;
	Map = Other;
	bool bCopied = Map.Num() == 1 && Map.Contains(10) && Map[10] == First;
	Other.Add(20, Second);
	return bCopied && !Map.Contains(20) && Map.Num() == 1 && Other.Num() == 2;
}

bool EmptyConstructionUObject()
{
	TMap<int, UObject> Map;
	UObject Probe = NewObject(GetTransientPackage(), UTMapTestItem_3::StaticClass(), FName("EmptyConstruction_Probe"), true);
	return Map.IsEmpty() && Map.Num() == 0 && !Map.Contains(42) && Probe != nullptr;
}

void FillByCopyAssignUObject(TMap<int, UObject>& Result)
{
	TMap<int, UObject> Source;
	Source.Add(10, NewObject(GetTransientPackage(), UTMapTestItem_3::StaticClass(), FName("CopyAssign_Fill_0"), true));
	Source.Add(20, NewObject(GetTransientPackage(), UTMapTestItem_3::StaticClass(), FName("CopyAssign_Fill_1"), true));
	Source.Add(30, NewObject(GetTransientPackage(), UTMapTestItem_3::StaticClass(), FName("CopyAssign_Fill_2"), true));
	Result = Source;
}

void FillByForEachPairUObject(TMap<int, UObject>& Result)
{
	TMap<int, UObject> Source;
	Source.Add(10, NewObject(GetTransientPackage(), UTMapTestItem_3::StaticClass(), FName("ForEach_Fill_0"), true));
	Source.Add(20, NewObject(GetTransientPackage(), UTMapTestItem_3::StaticClass(), FName("ForEach_Fill_1"), true));
	Source.Add(30, NewObject(GetTransientPackage(), UTMapTestItem_3::StaticClass(), FName("ForEach_Fill_2"), true));
	for (auto& __Pair : Source)
	{
		int Key = __Pair.Key;
		UObject Value = __Pair.Value;
		Result.Add(Key, Value);
	}
}

void FillByGetKeysListsPresentKeysUObject(TMap<int, UObject>& Result)
{
	Result.Add(10, NewObject(GetTransientPackage(), UTMapTestItem_3::StaticClass(), FName("GetKeys_Fill_0"), true));
	Result.Add(20, NewObject(GetTransientPackage(), UTMapTestItem_3::StaticClass(), FName("GetKeys_Fill_1"), true));
	Result.Add(30, NewObject(GetTransientPackage(), UTMapTestItem_3::StaticClass(), FName("GetKeys_Fill_2"), true));
}

void FillByGetValuesListsStoredValuesUObject(TMap<int, UObject>& Result)
{
	Result.Add(10, NewObject(GetTransientPackage(), UTMapTestItem_3::StaticClass(), FName("GetValues_Fill_0"), true));
	Result.Add(20, NewObject(GetTransientPackage(), UTMapTestItem_3::StaticClass(), FName("GetValues_Fill_1"), true));
	Result.Add(30, NewObject(GetTransientPackage(), UTMapTestItem_3::StaticClass(), FName("GetValues_Fill_2"), true));
}

bool ForEachPairUObject()
{
	TMap<int, UObject> Map;
	UObject First = NewObject(GetTransientPackage(), UTMapTestItem_3::StaticClass(), FName("ForEach_First"), true);
	UObject Second = NewObject(GetTransientPackage(), UTMapTestItem_3::StaticClass(), FName("ForEach_Second"), true);
	if (First == nullptr || Second == nullptr || First == Second)
	{
		return false;
	}
	Map.Add(10, First);
	Map.Add(20, Second);
	int ValueCount = 0;
	for (auto& __ValPair : Map)
	{
		UObject Value = __ValPair.Value;
		if (Value == First || Value == Second)
		{
			ValueCount += 1;
		}
	}
	int PairCount = 0;
	for (auto& __Pair : Map)
	{
		int Key = __Pair.Key;
		UObject Value = __Pair.Value;
		PairCount += 1;
		if (Key != 10 && Key != 20)
		{
			PairCount = -1;
		}
	}
	return ValueCount == 2 && PairCount == 2;
}

bool GetKeysListsPresentKeysUObject()
{
	TMap<int, UObject> Map;
	UObject First = NewObject(GetTransientPackage(), UTMapTestItem_3::StaticClass(), FName("GetKeys_First"), true);
	if (First == nullptr)
	{
		return false;
	}
	Map.Add(10, First);
	Map.Add(20, First);
	TArray<int> Keys;
	Map.GetKeys(Keys);
	return Keys.Num() == 2 && Keys.Contains(10) && Keys.Contains(20);
}

bool GetValuesListsStoredValuesUObject()
{
	TMap<int, UObject> Map;
	UObject First = NewObject(GetTransientPackage(), UTMapTestItem_3::StaticClass(), FName("GetValues_First"), true);
	UObject Second = NewObject(GetTransientPackage(), UTMapTestItem_3::StaticClass(), FName("GetValues_Second"), true);
	if (First == nullptr || Second == nullptr || First == Second)
	{
		return false;
	}
	Map.Add(10, First);
	Map.Add(20, Second);
	TArray<UObject> Values;
	Map.GetValues(Values);
	return Values.Num() == 2 && Values.Contains(First) && Values.Contains(Second);
}

void MutateCopyAssignUObject(TMap<int, UObject>& Values)
{
	TMap<int, UObject> Source;
	Source.Add(10, NewObject(GetTransientPackage(), UTMapTestItem_3::StaticClass(), FName("CopyAssign_Mutate_0"), true));
	Source.Add(20, NewObject(GetTransientPackage(), UTMapTestItem_3::StaticClass(), FName("CopyAssign_Mutate_1"), true));
	Source.Add(30, NewObject(GetTransientPackage(), UTMapTestItem_3::StaticClass(), FName("CopyAssign_Mutate_2"), true));
	Values = Source;
}

void MutateForEachPairUObject(TMap<int, UObject>& Values)
{
	int Count = 0;
	for (auto& __Pair : Values)
	{
		int Key = __Pair.Key;
		UObject Value = __Pair.Value;
		if (Value != nullptr)
		{
			Count += 1;
		}
	}
	Values.Add(30, NewObject(GetTransientPackage(), UTMapTestItem_3::StaticClass(), FName("ForEach_Mutate"), true));
}

void MutateGetKeysListsPresentKeysUObject(TMap<int, UObject>& Values)
{
	Values.Add(30, NewObject(GetTransientPackage(), UTMapTestItem_3::StaticClass(), FName("GetKeys_Mutate"), true));
}

void MutateGetValuesListsStoredValuesUObject(TMap<int, UObject>& Values)
{
	Values.Add(30, NewObject(GetTransientPackage(), UTMapTestItem_3::StaticClass(), FName("GetValues_Mutate"), true));
}

bool ReadCopyAssignUObject(const TMap<int, UObject>& Values)
{
	return Values.Num() == 3
		&& Values.Contains(10) && Values.Contains(20) && Values.Contains(30)
		&& Values[10] != nullptr && Values[20] != nullptr && Values[30] != nullptr;
}

bool ReadForEachPairUObject(const TMap<int, UObject>& Values)
{
	int Count = 0;
	for (const auto& __Pair : Values)
	{
		int Key = __Pair.Key;
		const UObject Value = __Pair.Value;
		if (!Values.Contains(Key) || Values[Key] != Value || Value == nullptr)
		{
			return false;
		}
		Count += 1;
	}
	return Count == 3;
}

bool ReadGetKeysListsPresentKeysUObject(const TMap<int, UObject>& Values)
{
	TArray<int> Keys;
	Values.GetKeys(Keys);
	return Keys.Num() == 3 && Keys.Contains(10) && Keys.Contains(20) && Keys.Contains(30);
}

bool ReadGetValuesListsStoredValuesUObject(const TMap<int, UObject>& Values)
{
	TArray<UObject> OutValues;
	Values.GetValues(OutValues);
	return OutValues.Num() == 3
		&& OutValues[0] != nullptr
		&& OutValues[1] != nullptr
		&& OutValues[2] != nullptr;
}

bool Verify_UObjectKeysValuesCopyAndIterators()
{
	if (!CopyAssignUObject()) return false;
	if (!EmptyConstructionUObject()) return false;
	if (!ForEachPairUObject()) return false;
	if (!GetKeysListsPresentKeysUObject()) return false;
	if (!GetValuesListsStoredValuesUObject()) return false;
	TMap<int, UObject> Map_CopyAssignUObject;
	FillByCopyAssignUObject(Map_CopyAssignUObject);
	if (!ReadCopyAssignUObject(Map_CopyAssignUObject)) return false;
	MutateCopyAssignUObject(Map_CopyAssignUObject);
	TMap<int, UObject> Map_ForEachPairUObject;
	FillByForEachPairUObject(Map_ForEachPairUObject);
	if (!ReadForEachPairUObject(Map_ForEachPairUObject)) return false;
	MutateForEachPairUObject(Map_ForEachPairUObject);
	TMap<int, UObject> Map_GetKeysListsPresentKeysUObject;
	FillByGetKeysListsPresentKeysUObject(Map_GetKeysListsPresentKeysUObject);
	if (!ReadGetKeysListsPresentKeysUObject(Map_GetKeysListsPresentKeysUObject)) return false;
	MutateGetKeysListsPresentKeysUObject(Map_GetKeysListsPresentKeysUObject);
	TMap<int, UObject> Map_GetValuesListsStoredValuesUObject;
	FillByGetValuesListsStoredValuesUObject(Map_GetValuesListsStoredValuesUObject);
	if (!ReadGetValuesListsStoredValuesUObject(Map_GetValuesListsStoredValuesUObject)) return false;
	MutateGetValuesListsStoredValuesUObject(Map_GetValuesListsStoredValuesUObject);
	return true;
}
/** @end */

/**
 * @begin PropertiesAndStructs
 * @summary UPROPERTY TMaps and AActor UObject references.
 */
UCLASS()
class UTMapPropertyHost : UObject
{
	UPROPERTY()
	TMap<int, int> Ints;

	UPROPERTY()
	TMap<FString, int> Strings;

	UPROPERTY()
	TMap<FName, int> Names;

	UPROPERTY()
	TMap<int, FVector> Vectors;

	UPROPERTY()
	TMap<FString, FName> StringToName;
}

bool ObjectProperty()
{
	UTMapPropertyHost Host = Cast<UTMapPropertyHost>(
		NewObject(GetTransientPackage(), UTMapPropertyHost::StaticClass(), FName("TMapProperty_Host"), true));
	if (Host == nullptr)
	{
		return false;
	}

	if (Host.Ints.Num() != 0 || Host.Strings.Num() != 0
		|| Host.Names.Num() != 0 || Host.Vectors.Num() != 0
		|| Host.StringToName.Num() != 0)
	{
		return false;
	}

	Host.Ints.Add(10, 100);
	Host.Ints.Add(20, 200);
	if (Host.Ints.Num() != 2 || Host.Ints[10] != 100 || Host.Ints[20] != 200)
	{
		return false;
	}

	Host.Strings.Add("alpha", 1);
	Host.Strings.Add("beta", 2);
	if (Host.Strings.Num() != 2 || Host.Strings["alpha"] != 1 || Host.Strings["beta"] != 2)
	{
		return false;
	}

	Host.Names.Add(FName("Player"), 1);
	Host.Names.Add(FName("Enemy"), 2);
	if (Host.Names.Num() != 2 || Host.Names[FName("Player")] != 1 || Host.Names[FName("Enemy")] != 2)
	{
		return false;
	}

	Host.Vectors.Add(1, FVector(1.0f, 0.0f, 0.0f));
	Host.Vectors.Add(2, FVector(0.0f, 1.0f, 0.0f));
	if (Host.Vectors.Num() != 2
		|| !Host.Vectors[1].Equals(FVector(1.0f, 0.0f, 0.0f))
		|| !Host.Vectors[2].Equals(FVector(0.0f, 1.0f, 0.0f)))
	{
		return false;
	}

	Host.StringToName.Add("StringKey", FName("StringName"));
	return Host.StringToName.Num() == 1 && Host.StringToName["StringKey"] == FName("StringName");
}

UCLASS()
class ATMapUObjectReferencesActor : AActor
{
	UPROPERTY()
	TMap<int, AActor> ActorReferences;

	UPROPERTY()
	int ActorCount;

	UPROPERTY()
	bool bContainsSelf;

	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
		ActorReferences.Add(0, this);
		AActor Child1 = SpawnActor(AActor::StaticClass(), FVector::ZeroVector);
		AActor Child2 = SpawnActor(AActor::StaticClass(), FVector(100, 0, 0));
		ActorReferences.Add(1, Child1);
		ActorReferences.Add(2, Child2);
		ActorCount = ActorReferences.Num();
		bContainsSelf = ActorReferences.Contains(0);
		if (ActorReferences[0] != this)
		{
			ActorCount = -1;
		}
	}
}

bool Verify_PropertiesAndStructs()
{
	if (!ObjectProperty()) return false;
	if (ATMapUObjectReferencesActor::StaticClass() == nullptr) return false;
	return true;
}
/** @end */

/**
 * @begin StructsContainingArrays
 * @summary USTRUCT containing TArray stored inside a UPROPERTY TMap.
 * @topic IsolatedEngine
 */
USTRUCT()
struct FMapPayload
{
	UPROPERTY()
	int Score = 0;

	UPROPERTY()
	FString Label;

	UPROPERTY()
	TArray<int> Values;
}

UCLASS()
class UTMapStructPayloadHost : UObject
{
	UPROPERTY()
	TMap<int, FMapPayload> Payloads;
}

bool StructsContainingArrays()
{
	UTMapStructPayloadHost Host = Cast<UTMapStructPayloadHost>(
		NewObject(GetTransientPackage(), UTMapStructPayloadHost::StaticClass(), FName("TMapStructPayload_Host"), true));
	if (Host == nullptr)
	{
		return false;
	}

	if (Host.Payloads.Num() != 0)
	{
		return false;
	}

	FMapPayload First;
	First.Score = 11;
	First.Label = "First";
	First.Values.Add(1);
	First.Values.Add(2);

	FMapPayload Second;
	Second.Score = 22;
	Second.Label = "Second";
	Second.Values.Add(10);
	Second.Values.Add(20);
	Second.Values.Add(30);

	Host.Payloads.Add(1, First);
	Host.Payloads.Add(2, Second);

	FMapPayload Found;
	if (!Host.Payloads.Find(2, Found)
		|| Found.Score != 22
		|| Found.Label != "Second"
		|| Found.Values.Num() != 3)
	{
		return false;
	}

	FMapPayload Replacement;
	Replacement.Score = 33;
	Replacement.Label = "Replacement";
	Replacement.Values.Add(7);
	Host.Payloads.Add(1, Replacement);

	if (Host.Payloads.Num() != 2
		|| Host.Payloads[1].Score != 33
		|| Host.Payloads[1].Label != "Replacement"
		|| Host.Payloads[2].Values[0] != 10)
	{
		return false;
	}

	TArray<int> CopiedSecondInner = Host.Payloads[2].Values;
	Host.Payloads[2].Values.Add(99);
	return CopiedSecondInner.Num() == 3
		&& Host.Payloads[2].Values.Num() == 4
		&& Host.Payloads[2].Values[3] == 99
		&& CopiedSecondInner[0] == 10
		&& CopiedSecondInner[2] == 30;
}

bool Verify_StructsContainingArrays()
{
	if (!StructsContainingArrays()) return false;
	return true;
}
/** @end */

/**
 * @begin NestedContainers
 * @summary Promoted non-UPROPERTY nested TMap, TArray, and TSet container cases.
 */
void NestedLocal()
{
	TMap<int, TMap<int, int>> Nested;
}

void NestedLocalDeep()
{
	TMap<int, TMap<int, TMap<int, int>>> Nested;
}

void NestedParam(TMap<int, TMap<int, int>> Values)
{
}

TMap<int, TMap<int, int>> NestedReturn()
{
	TMap<int, TMap<int, int>> Values;
	return Values;
}

void OfArraysLocal()
{
	TMap<int, TArray<int>> Groups;
}

void OfSetsLocal()
{
	TMap<int, TSet<int>> Groups;
}

bool Verify_NestedContainers()
{
	NestedLocal();
	NestedLocalDeep();
	TMap<int, TMap<int, int>> NestedArg;
	NestedParam(NestedArg);
	TMap<int, TMap<int, int>> NestedRet = NestedReturn();
	if (NestedRet.Num() != 0) return false;
	OfArraysLocal();
	OfSetsLocal();
	return true;
}
/** @end */
