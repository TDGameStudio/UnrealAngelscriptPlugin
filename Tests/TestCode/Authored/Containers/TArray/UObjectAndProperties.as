/**
 * @summary UObject, UPROPERTY, USTRUCT, math struct, and promoted nested-container TArray tests.
 * @topic Containers, TArray, GameHost, Positive, UObject
 */

/**
 * @begin UObjectAddAndAppend
 * @summary TArray<UObject> Add, AddUnique, Append, and Insert operations.
 */
UCLASS()
class UTArrayTestItem : UObject
{
}

bool AddAndOrderUObject()
{
	TArray<UObject> Values;
	UObject First = NewObject(GetTransientPackage(), UTArrayTestItem::StaticClass(), FName("AddAndOrder_First"), true);
	UObject Second = NewObject(GetTransientPackage(), UTArrayTestItem::StaticClass(), FName("AddAndOrder_Second"), true);
	Values.Add(First);
	Values.Add(Second);
	return Values.Num() == 2 && Values[0] == First && Values[1] == Second;
}

bool AddUniqueRejectsDuplicateUObject()
{
	TArray<UObject> Values;
	UObject First = NewObject(GetTransientPackage(), UTArrayTestItem::StaticClass(), FName("AddUnique_First"), true);
	UObject Second = NewObject(GetTransientPackage(), UTArrayTestItem::StaticClass(), FName("AddUnique_Second"), true);
	Values.Add(First);
	bool bDuplicate = Values.AddUnique(First);
	bool bUnique = Values.AddUnique(Second);
	return !bDuplicate && bUnique && Values.Num() == 2 && Values.Contains(Second);
}

bool AppendOtherArrayUObject()
{
	TArray<UObject> Values;
	UObject First = NewObject(GetTransientPackage(), UTArrayTestItem::StaticClass(), FName("AppendOther_First"), true);
	UObject Second = NewObject(GetTransientPackage(), UTArrayTestItem::StaticClass(), FName("AppendOther_Second"), true);
	UObject Third = NewObject(GetTransientPackage(), UTArrayTestItem::StaticClass(), FName("AppendOther_Third"), true);
	Values.Add(First);
	TArray<UObject> Other;
	Other.Add(Second);
	Other.Add(Third);
	Values.Append(Other);
	TArray<UObject> EmptyOther;
	Values.Append(EmptyOther);
	return Values.Num() == 3 && Values[1] == Second && Values[2] == Third && Other.Num() == 2;
}

void AppendWithAddUObject(TArray<UObject>& Values)
{
	Values.Add(NewObject(GetTransientPackage(), UTArrayTestItem::StaticClass(), FName("AppendWithAdd_Tail"), true));
}

void FillByAddUObject(TArray<UObject>& Result)
{
	Result.Add(NewObject(GetTransientPackage(), UTArrayTestItem::StaticClass(), FName("FillByAdd_0"), true));
	Result.Add(NewObject(GetTransientPackage(), UTArrayTestItem::StaticClass(), FName("FillByAdd_1"), true));
	Result.Add(NewObject(GetTransientPackage(), UTArrayTestItem::StaticClass(), FName("FillByAdd_2"), true));
}

void FillByAddUniqueRejectsDuplicateUObject(TArray<UObject>& Result)
{
	UObject First = NewObject(GetTransientPackage(), UTArrayTestItem::StaticClass(), FName("FillByAddUnique_0"), true);
	UObject Second = NewObject(GetTransientPackage(), UTArrayTestItem::StaticClass(), FName("FillByAddUnique_1"), true);
	UObject Third = NewObject(GetTransientPackage(), UTArrayTestItem::StaticClass(), FName("FillByAddUnique_2"), true);
	Result.AddUnique(First);
	Result.AddUnique(Second);
	Result.AddUnique(First);
	Result.AddUnique(Third);
}

void FillByAppendOtherArrayUObject(TArray<UObject>& Result)
{
	Result.Add(NewObject(GetTransientPackage(), UTArrayTestItem::StaticClass(), FName("FillByAppend_0"), true));
	TArray<UObject> Other;
	Other.Add(NewObject(GetTransientPackage(), UTArrayTestItem::StaticClass(), FName("FillByAppend_1"), true));
	Other.Add(NewObject(GetTransientPackage(), UTArrayTestItem::StaticClass(), FName("FillByAppend_2"), true));
	Result.Append(Other);
}

void FillByInsertShiftsFollowingUObject(TArray<UObject>& Result)
{
	Result.Add(NewObject(GetTransientPackage(), UTArrayTestItem::StaticClass(), FName("FillByInsert_0"), true));
	Result.Add(NewObject(GetTransientPackage(), UTArrayTestItem::StaticClass(), FName("FillByInsert_1"), true));
	Result.Add(NewObject(GetTransientPackage(), UTArrayTestItem::StaticClass(), FName("FillByInsert_2"), true));
	Result.Insert(NewObject(GetTransientPackage(), UTArrayTestItem::StaticClass(), FName("FillByInsert_Mid"), true), 1);
}

bool InsertShiftsFollowingUObject()
{
	TArray<UObject> Values;
	UObject First = NewObject(GetTransientPackage(), UTArrayTestItem::StaticClass(), FName("InsertShiftsFollowing_First"), true);
	UObject Third = NewObject(GetTransientPackage(), UTArrayTestItem::StaticClass(), FName("InsertShiftsFollowing_Third"), true);
	UObject Mid = NewObject(GetTransientPackage(), UTArrayTestItem::StaticClass(), FName("InsertShiftsFollowing_Mid"), true);
	UObject Head = NewObject(GetTransientPackage(), UTArrayTestItem::StaticClass(), FName("InsertShiftsFollowing_Head"), true);
	Values.Add(First);
	Values.Add(Third);
	Values.Insert(Mid, 1);
	bool bInsertedAtOne = Values.Num() == 3 && Values[0] == First && Values[1] == Mid && Values[2] == Third;
	Values.Insert(Head);
	return bInsertedAtOne && Values[0] == Head && Values.Num() == 4;
}

void MutateAddUniqueRejectsDuplicateUObject(TArray<UObject>& Values)
{
	Values.AddUnique(NewObject(GetTransientPackage(), UTArrayTestItem::StaticClass(), FName("MutateAddUnique_New"), true));
	UObject Duplicate = Values[1];
	Values.AddUnique(Duplicate);
}

void MutateAppendOtherArrayUObject(TArray<UObject>& Values)
{
	TArray<UObject> Other;
	Other.Add(NewObject(GetTransientPackage(), UTArrayTestItem::StaticClass(), FName("MutateAppend_1"), true));
	Other.Add(NewObject(GetTransientPackage(), UTArrayTestItem::StaticClass(), FName("MutateAppend_2"), true));
	Values.Append(Other);
}

void MutateInsertShiftsFollowingUObject(TArray<UObject>& Values)
{
	Values.Insert(NewObject(GetTransientPackage(), UTArrayTestItem::StaticClass(), FName("MutateInsert_Mid"), true), 1);
}

bool ReadAddOrderUObject(const TArray<UObject>& Values)
{
	return Values.Num() == 3
		&& Values[0] != nullptr && Values[1] != nullptr && Values[2] != nullptr
		&& Values[0] != Values[1] && Values[1] != Values[2] && Values[0] != Values[2];
}

bool ReadAddUniqueRejectsDuplicateUObject(const TArray<UObject>& Values)
{
	return Values.Num() == 3
		&& Values[0] != nullptr && Values[1] != nullptr && Values[2] != nullptr
		&& Values[0] != Values[1] && Values[1] != Values[2] && Values[0] != Values[2];
}

bool ReadAppendOtherArrayUObject(const TArray<UObject>& Values)
{
	return Values.Num() == 3
		&& Values[0] != nullptr && Values[1] != nullptr && Values[2] != nullptr
		&& Values[0] != Values[1] && Values[1] != Values[2] && Values[0] != Values[2];
}

bool ReadInsertShiftsFollowingUObject(const TArray<UObject>& Values)
{
	return Values.Num() == 4
		&& Values[0] != nullptr && Values[1] != nullptr && Values[2] != nullptr && Values[3] != nullptr
		&& Values[0] != Values[1] && Values[1] != Values[2] && Values[2] != Values[3];
}

bool Verify_UObjectAddAndAppend()
{
	if (!AddAndOrderUObject()) return false;
	if (!AddUniqueRejectsDuplicateUObject()) return false;
	if (!AppendOtherArrayUObject()) return false;
	TArray<UObject> Arr_AppendWithAddUObject;
	AppendWithAddUObject(Arr_AppendWithAddUObject);
	if (Arr_AppendWithAddUObject.Num() != 1) return false;
	if (!InsertShiftsFollowingUObject()) return false;
	TArray<UObject> Arr_AddOrderUObject;
	FillByAddUObject(Arr_AddOrderUObject);
	if (!ReadAddOrderUObject(Arr_AddOrderUObject)) return false;
	TArray<UObject> Arr_AddUniqueRejectsDuplicateUObject;
	FillByAddUniqueRejectsDuplicateUObject(Arr_AddUniqueRejectsDuplicateUObject);
	if (!ReadAddUniqueRejectsDuplicateUObject(Arr_AddUniqueRejectsDuplicateUObject)) return false;
	MutateAddUniqueRejectsDuplicateUObject(Arr_AddUniqueRejectsDuplicateUObject);
	TArray<UObject> Arr_AppendOtherArrayUObject;
	FillByAppendOtherArrayUObject(Arr_AppendOtherArrayUObject);
	if (!ReadAppendOtherArrayUObject(Arr_AppendOtherArrayUObject)) return false;
	MutateAppendOtherArrayUObject(Arr_AppendOtherArrayUObject);
	TArray<UObject> Arr_InsertShiftsFollowingUObject;
	FillByInsertShiftsFollowingUObject(Arr_InsertShiftsFollowingUObject);
	if (!ReadInsertShiftsFollowingUObject(Arr_InsertShiftsFollowingUObject)) return false;
	MutateInsertShiftsFollowingUObject(Arr_InsertShiftsFollowingUObject);
	return true;
}
/** @end */

/**
 * @begin UObjectRemoveAndReset
 * @summary TArray<UObject> Remove, Empty, and Reset operations.
 */
bool EmptyClearsNumUObject()
{
	TArray<UObject> Values;
	Values.Add(NewObject(GetTransientPackage(), UTArrayTestItem::StaticClass(), FName("EmptyClears_0"), true));
	Values.Add(NewObject(GetTransientPackage(), UTArrayTestItem::StaticClass(), FName("EmptyClears_1"), true));
	Values.Empty();
	bool bDefaultEmpty = Values.IsEmpty() && Values.Num() == 0;
	Values.Add(NewObject(GetTransientPackage(), UTArrayTestItem::StaticClass(), FName("EmptyClears_Again"), true));
	Values.Empty(8);
	return bDefaultEmpty && Values.IsEmpty() && Values.Max() >= 8;
}

void FillByEmptyClearsNumUObject(TArray<UObject>& Result)
{
	Result.Add(NewObject(GetTransientPackage(), UTArrayTestItem::StaticClass(), FName("FillByEmpty_0"), true));
	Result.Add(NewObject(GetTransientPackage(), UTArrayTestItem::StaticClass(), FName("FillByEmpty_1"), true));
	Result.Add(NewObject(GetTransientPackage(), UTArrayTestItem::StaticClass(), FName("FillByEmpty_2"), true));
	Result.Empty();
}

void FillByRemoveAllMatchesUObject(TArray<UObject>& Result)
{
	UObject First = NewObject(GetTransientPackage(), UTArrayTestItem::StaticClass(), FName("FillByRemoveAllMatches_A"), true);
	UObject Match = NewObject(GetTransientPackage(), UTArrayTestItem::StaticClass(), FName("FillByRemoveAllMatches_B"), true);
	UObject Third = NewObject(GetTransientPackage(), UTArrayTestItem::StaticClass(), FName("FillByRemoveAllMatches_C"), true);
	UObject Fourth = NewObject(GetTransientPackage(), UTArrayTestItem::StaticClass(), FName("FillByRemoveAllMatches_D"), true);
	UObject Fifth = NewObject(GetTransientPackage(), UTArrayTestItem::StaticClass(), FName("FillByRemoveAllMatches_E"), true);
	Result.Add(First);
	Result.Add(Match);
	Result.Add(Third);
	Result.Add(Match);
	Result.Add(Fourth);
	Result.Add(Match);
	Result.Add(Fifth);
	Result.Remove(Match);
}

void FillByRemoveAtIndexUObject(TArray<UObject>& Result)
{
	Result.Add(NewObject(GetTransientPackage(), UTArrayTestItem::StaticClass(), FName("FillByRemoveAtIndex_A"), true));
	Result.Add(NewObject(GetTransientPackage(), UTArrayTestItem::StaticClass(), FName("FillByRemoveAtIndex_B"), true));
	Result.Add(NewObject(GetTransientPackage(), UTArrayTestItem::StaticClass(), FName("FillByRemoveAtIndex_C"), true));
	Result.Add(NewObject(GetTransientPackage(), UTArrayTestItem::StaticClass(), FName("FillByRemoveAtIndex_D"), true));
	Result.RemoveAt(0);
}

void FillByRemoveAtSwapUObject(TArray<UObject>& Result)
{
	Result.Add(NewObject(GetTransientPackage(), UTArrayTestItem::StaticClass(), FName("FillByRemoveAtSwap_A"), true));
	Result.Add(NewObject(GetTransientPackage(), UTArrayTestItem::StaticClass(), FName("FillByRemoveAtSwap_B"), true));
	Result.Add(NewObject(GetTransientPackage(), UTArrayTestItem::StaticClass(), FName("FillByRemoveAtSwap_C"), true));
	Result.Add(NewObject(GetTransientPackage(), UTArrayTestItem::StaticClass(), FName("FillByRemoveAtSwap_D"), true));
	Result.RemoveAtSwap(0);
}

void FillByRemoveSinglePreservesOrderUObject(TArray<UObject>& Result)
{
	UObject First = NewObject(GetTransientPackage(), UTArrayTestItem::StaticClass(), FName("FillByRemoveSingle_A"), true);
	UObject Match = NewObject(GetTransientPackage(), UTArrayTestItem::StaticClass(), FName("FillByRemoveSingle_B"), true);
	UObject Third = NewObject(GetTransientPackage(), UTArrayTestItem::StaticClass(), FName("FillByRemoveSingle_C"), true);
	Result.Add(First);
	Result.Add(Match);
	Result.Add(Match);
	Result.Add(Third);
	Result.RemoveSingle(Match);
}

void FillByRemoveSwapUObject(TArray<UObject>& Result)
{
	UObject First = NewObject(GetTransientPackage(), UTArrayTestItem::StaticClass(), FName("FillByRemoveSwap_A"), true);
	UObject Match = NewObject(GetTransientPackage(), UTArrayTestItem::StaticClass(), FName("FillByRemoveSwap_B"), true);
	UObject Third = NewObject(GetTransientPackage(), UTArrayTestItem::StaticClass(), FName("FillByRemoveSwap_C"), true);
	Result.Add(First);
	Result.Add(Match);
	Result.Add(Third);
	Result.Add(Match);
	Result.RemoveSwap(Match);
}

void FillThenResetUObject(TArray<UObject>& Result)
{
	Result.Add(NewObject(GetTransientPackage(), UTArrayTestItem::StaticClass(), FName("FillThenReset_0"), true));
	Result.Add(NewObject(GetTransientPackage(), UTArrayTestItem::StaticClass(), FName("FillThenReset_1"), true));
	Result.Add(NewObject(GetTransientPackage(), UTArrayTestItem::StaticClass(), FName("FillThenReset_2"), true));
	Result.Reset();
}

void MutateEmptyClearsNumUObject(TArray<UObject>& Values)
{
	Values.Empty();
}

void MutateRemoveAllMatchesUObject(TArray<UObject>& Values)
{
	UObject Match = Values[1];
	Values.Remove(Match);
}

void MutateRemoveAtIndexUObject(TArray<UObject>& Values)
{
	Values.RemoveAt(0);
}

void MutateRemoveAtSwapUObject(TArray<UObject>& Values)
{
	Values.RemoveAtSwap(0);
}

void MutateRemoveSinglePreservesOrderUObject(TArray<UObject>& Values)
{
	UObject Match = Values[1];
	Values.RemoveSingle(Match);
}

void MutateRemoveSwapUObject(TArray<UObject>& Values)
{
	UObject Match = Values[1];
	Values.RemoveSwap(Match);
}

void MutateResetClearsNumUObject(TArray<UObject>& Values)
{
	Values.Reset();
}

bool ReadEmptyClearsNumUObject(const TArray<UObject>& Values)
{
	return Values.IsEmpty() && Values.Num() == 0;
}

bool ReadRemoveAllMatchesUObject(const TArray<UObject>& Values)
{
	return Values.Num() == 4
		&& Values[0] != nullptr && Values[1] != nullptr && Values[2] != nullptr && Values[3] != nullptr;
}

bool ReadRemoveAtIndexUObject(const TArray<UObject>& Values)
{
	return Values.Num() == 2 && Values[0] != nullptr && Values[1] != nullptr;
}

bool ReadRemoveAtSwapUObject(const TArray<UObject>& Values)
{
	return Values.Num() == 3
		&& Values[0] != nullptr && Values[1] != nullptr && Values[2] != nullptr;
}

bool ReadRemoveSinglePreservesOrderUObject(const TArray<UObject>& Values)
{
	return Values.Num() == 3
		&& Values[0] != nullptr && Values[1] != nullptr && Values[2] != nullptr;
}

bool ReadRemoveSwapUObject(const TArray<UObject>& Values)
{
	return Values.Num() == 2
		&& Values[0] != nullptr && Values[1] != nullptr;
}

bool ReadResetClearsNumUObject(const TArray<UObject>& Values)
{
	return Values.Num() == 0 && Values.IsEmpty();
}

bool RemoveAllMatchesUObject()
{
	UObject First = NewObject(GetTransientPackage(), UTArrayTestItem::StaticClass(), FName("RemoveAllMatches_First"), true);
	UObject Second = NewObject(GetTransientPackage(), UTArrayTestItem::StaticClass(), FName("RemoveAllMatches_Second"), true);
	UObject MissingHandle = NewObject(GetTransientPackage(), UTArrayTestItem::StaticClass(), FName("RemoveAllMatches_Missing"), true);
	TArray<UObject> Values;
	Values.Add(First);
	Values.Add(Second);
	Values.Add(First);
	int Removed = Values.Remove(First);
	int Missing = Values.Remove(MissingHandle);
	return Removed == 2 && Missing == 0 && Values.Num() == 1 && Values[0] == Second;
}

bool RemoveAtIndexUObject()
{
	UObject First = NewObject(GetTransientPackage(), UTArrayTestItem::StaticClass(), FName("RemoveAtIndex_First"), true);
	UObject Second = NewObject(GetTransientPackage(), UTArrayTestItem::StaticClass(), FName("RemoveAtIndex_Second"), true);
	UObject Third = NewObject(GetTransientPackage(), UTArrayTestItem::StaticClass(), FName("RemoveAtIndex_Third"), true);
	TArray<UObject> Values;
	Values.Add(First);
	Values.Add(Second);
	Values.Add(Third);
	Values.RemoveAt(1);
	return Values.Num() == 2 && Values[0] == First && Values[1] == Third;
}

bool RemoveAtSwapUObject()
{
	UObject First = NewObject(GetTransientPackage(), UTArrayTestItem::StaticClass(), FName("RemoveAtSwap_First"), true);
	UObject Second = NewObject(GetTransientPackage(), UTArrayTestItem::StaticClass(), FName("RemoveAtSwap_Second"), true);
	UObject Third = NewObject(GetTransientPackage(), UTArrayTestItem::StaticClass(), FName("RemoveAtSwap_Third"), true);
	TArray<UObject> Values;
	Values.Add(First);
	Values.Add(Second);
	Values.Add(Third);
	Values.RemoveAtSwap(0);
	return Values.Num() == 2 && !Values.Contains(First);
}

bool RemoveSinglePreservesOrderUObject()
{
	UObject First = NewObject(GetTransientPackage(), UTArrayTestItem::StaticClass(), FName("RemoveSingle_First"), true);
	UObject Second = NewObject(GetTransientPackage(), UTArrayTestItem::StaticClass(), FName("RemoveSingle_Second"), true);
	UObject MissingHandle = NewObject(GetTransientPackage(), UTArrayTestItem::StaticClass(), FName("RemoveSingle_Missing"), true);
	TArray<UObject> Values;
	Values.Add(First);
	Values.Add(Second);
	Values.Add(First);
	int Removed = Values.RemoveSingle(First);
	int Missing = Values.RemoveSingle(MissingHandle);
	return Removed == 1 && Missing == 0 && Values.Num() == 2 && Values[0] == Second && Values[1] == First;
}

bool RemoveSwapUObject()
{
	UObject First = NewObject(GetTransientPackage(), UTArrayTestItem::StaticClass(), FName("RemoveSwap_First"), true);
	UObject Second = NewObject(GetTransientPackage(), UTArrayTestItem::StaticClass(), FName("RemoveSwap_Second"), true);
	UObject MissingHandle = NewObject(GetTransientPackage(), UTArrayTestItem::StaticClass(), FName("RemoveSwap_Missing"), true);
	TArray<UObject> Values;
	Values.Add(First);
	Values.Add(Second);
	Values.Add(First);
	int Removed = Values.RemoveSwap(First);
	int Missing = Values.RemoveSwap(MissingHandle);
	return Removed == 2 && Missing == 0 && Values.Num() == 1 && Values.Contains(Second);
}

bool ResetClearsNumUObject()
{
	TArray<UObject> Values;
	Values.Add(NewObject(GetTransientPackage(), UTArrayTestItem::StaticClass(), FName("ResetClearsNum_0"), true));
	Values.Add(NewObject(GetTransientPackage(), UTArrayTestItem::StaticClass(), FName("ResetClearsNum_1"), true));
	Values.Reset();
	bool bDefaultReset = Values.IsEmpty();
	Values.Add(NewObject(GetTransientPackage(), UTArrayTestItem::StaticClass(), FName("ResetClearsNum_2"), true));
	Values.Reset(4);
	return bDefaultReset && Values.IsEmpty() && Values.Max() >= 4;
}

bool Verify_UObjectRemoveAndReset()
{
	if (!EmptyClearsNumUObject()) return false;
	if (!RemoveAllMatchesUObject()) return false;
	if (!RemoveAtIndexUObject()) return false;
	if (!RemoveAtSwapUObject()) return false;
	if (!RemoveSinglePreservesOrderUObject()) return false;
	if (!RemoveSwapUObject()) return false;
	if (!ResetClearsNumUObject()) return false;
	TArray<UObject> Arr_EmptyClearsNumUObject;
	FillByEmptyClearsNumUObject(Arr_EmptyClearsNumUObject);
	if (!ReadEmptyClearsNumUObject(Arr_EmptyClearsNumUObject)) return false;
	MutateEmptyClearsNumUObject(Arr_EmptyClearsNumUObject);
	TArray<UObject> Arr_RemoveAllMatchesUObject;
	FillByRemoveAllMatchesUObject(Arr_RemoveAllMatchesUObject);
	if (!ReadRemoveAllMatchesUObject(Arr_RemoveAllMatchesUObject)) return false;
	MutateRemoveAllMatchesUObject(Arr_RemoveAllMatchesUObject);
	TArray<UObject> Arr_RemoveAtIndexUObject;
	FillByRemoveAtIndexUObject(Arr_RemoveAtIndexUObject);
	Arr_RemoveAtIndexUObject.RemoveAt(2);
	if (!ReadRemoveAtIndexUObject(Arr_RemoveAtIndexUObject)) return false;
	MutateRemoveAtIndexUObject(Arr_RemoveAtIndexUObject);
	TArray<UObject> Arr_RemoveAtSwapUObject;
	FillByRemoveAtSwapUObject(Arr_RemoveAtSwapUObject);
	if (!ReadRemoveAtSwapUObject(Arr_RemoveAtSwapUObject)) return false;
	MutateRemoveAtSwapUObject(Arr_RemoveAtSwapUObject);
	TArray<UObject> Arr_RemoveSinglePreservesOrderUObject;
	FillByRemoveSinglePreservesOrderUObject(Arr_RemoveSinglePreservesOrderUObject);
	if (!ReadRemoveSinglePreservesOrderUObject(Arr_RemoveSinglePreservesOrderUObject)) return false;
	MutateRemoveSinglePreservesOrderUObject(Arr_RemoveSinglePreservesOrderUObject);
	TArray<UObject> Arr_RemoveSwapUObject;
	FillByRemoveSwapUObject(Arr_RemoveSwapUObject);
	if (!ReadRemoveSwapUObject(Arr_RemoveSwapUObject)) return false;
	MutateRemoveSwapUObject(Arr_RemoveSwapUObject);
	TArray<UObject> Arr_ResetClearsNumUObject;
	FillThenResetUObject(Arr_ResetClearsNumUObject);
	if (!ReadResetClearsNumUObject(Arr_ResetClearsNumUObject)) return false;
	MutateResetClearsNumUObject(Arr_ResetClearsNumUObject);
	return true;
}
/** @end */

/**
 * @begin UObjectOrderAndQuery
 * @summary TArray<UObject> Swap, Shuffle, Contains, FindIndex, indexing, Last, and Num.
 */
bool ContainsReportsMembershipUObject()
{
	TArray<UObject> Empty;
	TArray<UObject> Values;
	UObject First = NewObject(GetTransientPackage(), UTArrayTestItem::StaticClass(), FName("Contains_First"), true);
	UObject Second = NewObject(GetTransientPackage(), UTArrayTestItem::StaticClass(), FName("Contains_Second"), true);
	UObject Stranger = NewObject(GetTransientPackage(), UTArrayTestItem::StaticClass(), FName("Contains_Stranger"), true);
	Values.Add(First);
	Values.Add(Second);
	return !Empty.Contains(First) && Values.Contains(Second) && !Values.Contains(Stranger);
}

void FillByContainsReportsMembershipUObject(TArray<UObject>& Result)
{
	Result.Add(NewObject(GetTransientPackage(), UTArrayTestItem::StaticClass(), FName("FillByContains_0"), true));
	Result.Add(NewObject(GetTransientPackage(), UTArrayTestItem::StaticClass(), FName("FillByContains_1"), true));
	Result.Add(NewObject(GetTransientPackage(), UTArrayTestItem::StaticClass(), FName("FillByContains_2"), true));
}

void FillByFindIndexReturnsFirstOrMinusOneUObject(TArray<UObject>& Result)
{
	UObject First = NewObject(GetTransientPackage(), UTArrayTestItem::StaticClass(), FName("FillByFindIndex_0"), true);
	UObject Second = NewObject(GetTransientPackage(), UTArrayTestItem::StaticClass(), FName("FillByFindIndex_1"), true);
	Result.Add(First);
	Result.Add(Second);
	Result.Add(First);
}

void FillByIndexAccessReadsAndWritesUObject(TArray<UObject>& Result)
{
	Result.Add(NewObject(GetTransientPackage(), UTArrayTestItem::StaticClass(), FName("FillByIndex_0"), true));
	Result.Add(NewObject(GetTransientPackage(), UTArrayTestItem::StaticClass(), FName("FillByIndex_1"), true));
	Result.Add(NewObject(GetTransientPackage(), UTArrayTestItem::StaticClass(), FName("FillByIndex_2"), true));
	Result[1] = NewObject(GetTransientPackage(), UTArrayTestItem::StaticClass(), FName("FillByIndex_W"), true);
}

void FillByLastValidIndexUObject(TArray<UObject>& Result)
{
	Result.Add(NewObject(GetTransientPackage(), UTArrayTestItem::StaticClass(), FName("FillByLastValidIndex_0"), true));
	Result.Add(NewObject(GetTransientPackage(), UTArrayTestItem::StaticClass(), FName("FillByLastValidIndex_1"), true));
	Result.Add(NewObject(GetTransientPackage(), UTArrayTestItem::StaticClass(), FName("FillByLastValidIndex_2"), true));
}

void FillByNumCountsElementsUObject(TArray<UObject>& Result)
{
	Result.Add(NewObject(GetTransientPackage(), UTArrayTestItem::StaticClass(), FName("FillByNum_0"), true));
	Result.Add(NewObject(GetTransientPackage(), UTArrayTestItem::StaticClass(), FName("FillByNum_1"), true));
	Result.Add(NewObject(GetTransientPackage(), UTArrayTestItem::StaticClass(), FName("FillByNum_2"), true));
}

void FillByShufflePreservesMembershipUObject(TArray<UObject>& Result)
{
	Result.Add(NewObject(GetTransientPackage(), UTArrayTestItem::StaticClass(), FName("FillByShuffle_0"), true));
	Result.Add(NewObject(GetTransientPackage(), UTArrayTestItem::StaticClass(), FName("FillByShuffle_1"), true));
	Result.Add(NewObject(GetTransientPackage(), UTArrayTestItem::StaticClass(), FName("FillByShuffle_2"), true));
	Result.Shuffle();
}

void FillBySwapElementsUObject(TArray<UObject>& Result)
{
	Result.Add(NewObject(GetTransientPackage(), UTArrayTestItem::StaticClass(), FName("FillBySwap_0"), true));
	Result.Add(NewObject(GetTransientPackage(), UTArrayTestItem::StaticClass(), FName("FillBySwap_1"), true));
	Result.Add(NewObject(GetTransientPackage(), UTArrayTestItem::StaticClass(), FName("FillBySwap_2"), true));
	Result.Swap(0, 2);
}

bool FindIndexReturnsFirstOrMinusOneUObject()
{
	TArray<UObject> Empty;
	TArray<UObject> Values;
	UObject First = NewObject(GetTransientPackage(), UTArrayTestItem::StaticClass(), FName("FindIndex_First"), true);
	UObject Second = NewObject(GetTransientPackage(), UTArrayTestItem::StaticClass(), FName("FindIndex_Second"), true);
	UObject Miss = NewObject(GetTransientPackage(), UTArrayTestItem::StaticClass(), FName("FindIndex_Miss"), true);
	Values.Add(First);
	Values.Add(Second);
	Values.Add(First);
	return Empty.FindIndex(First) == -1
		&& Values.FindIndex(First) == 0
		&& Values.FindIndex(Second) == 1
		&& Values.FindIndex(Miss) == -1;
}

bool IndexAccessReadsAndWritesUObject()
{
	TArray<UObject> Values;
	UObject First = NewObject(GetTransientPackage(), UTArrayTestItem::StaticClass(), FName("IndexAccess_First"), true);
	UObject Second = NewObject(GetTransientPackage(), UTArrayTestItem::StaticClass(), FName("IndexAccess_Second"), true);
	UObject Wrote = NewObject(GetTransientPackage(), UTArrayTestItem::StaticClass(), FName("IndexAccess_Wrote"), true);
	Values.Add(First);
	Values.Add(Second);
	UObject& Mutable = Values[0];
	bool bFirstMatches = Mutable == First;
	Mutable = Wrote;
	UObject AfterWrite = Values[0];
	UObject Last = Values[1];
	const TArray<UObject> ConstValues = Values;
	const UObject ConstFirst = ConstValues[0];
	return bFirstMatches && AfterWrite == Wrote && Last == Second && ConstFirst == Wrote;
}

bool LastValidIndexUObject()
{
	UObject First = NewObject(GetTransientPackage(), UTArrayTestItem::StaticClass(), FName("LastValidIndex_First"), true);
	UObject Second = NewObject(GetTransientPackage(), UTArrayTestItem::StaticClass(), FName("LastValidIndex_Second"), true);
	UObject Third = NewObject(GetTransientPackage(), UTArrayTestItem::StaticClass(), FName("LastValidIndex_Third"), true);
	UObject Wrote = NewObject(GetTransientPackage(), UTArrayTestItem::StaticClass(), FName("LastValidIndex_Wrote"), true);
	TArray<UObject> Values;
	Values.Add(First);
	Values.Add(Second);
	Values.Add(Third);
	UObject& LastMut = Values.Last();
	bool bLastIsThird = LastMut == Third;
	LastMut = Wrote;
	UObject& FromEnd = Values.Last(1);
	const TArray<UObject> ConstValues = Values;
	const UObject ConstLast = ConstValues.Last();
	const UObject ConstFromEnd = ConstValues.Last(1);
	return bLastIsThird && Values[2] == Wrote && FromEnd == Second && ConstLast == Wrote && ConstFromEnd == Second;
}

void MutateContainsReportsMembershipUObject(TArray<UObject>& Values)
{
	Values.Add(NewObject(GetTransientPackage(), UTArrayTestItem::StaticClass(), FName("MutateContains_Tail"), true));
}

void MutateFindIndexReturnsFirstOrMinusOneUObject(TArray<UObject>& Values)
{
	UObject Duplicate = Values[0];
	Values.Add(Duplicate);
}

void MutateIndexAccessReadsAndWritesUObject(TArray<UObject>& Values)
{
	Values[1] = NewObject(GetTransientPackage(), UTArrayTestItem::StaticClass(), FName("MutateIndex_Wrote"), true);
}

void MutateLastValidIndexUObject(TArray<UObject>& Values)
{
	Values.Last() = NewObject(GetTransientPackage(), UTArrayTestItem::StaticClass(), FName("MutateLastValidIndex_Wrote"), true);
}

void MutateNumCountsElementsUObject(TArray<UObject>& Values)
{
	Values.Add(NewObject(GetTransientPackage(), UTArrayTestItem::StaticClass(), FName("MutateNum_Tail"), true));
}

void MutateShufflePreservesMembershipUObject(TArray<UObject>& Values)
{
	Values.Shuffle();
}

void MutateSwapElementsUObject(TArray<UObject>& Values)
{
	Values.Swap(0, 2);
}

bool NumCountsElementsUObject()
{
	TArray<UObject> Empty;
	TArray<UObject> Values;
	UObject First = NewObject(GetTransientPackage(), UTArrayTestItem::StaticClass(), FName("Num_First"), true);
	UObject Second = NewObject(GetTransientPackage(), UTArrayTestItem::StaticClass(), FName("Num_Second"), true);
	Values.Add(First);
	Values.Add(Second);
	return Empty.Num() == 0 && Values.Num() == 2 && Values[0] == First && Values[1] == Second;
}

bool ReadContainsReportsMembershipUObject(const TArray<UObject>& Values)
{
	return Values.Num() == 3
		&& Values.Contains(Values[0]) && Values.Contains(Values[1]) && Values.Contains(Values[2])
		&& Values[0] != Values[1] && Values[1] != Values[2] && Values[0] != Values[2];
}

bool ReadFindIndexReturnsFirstOrMinusOneUObject(const TArray<UObject>& Values)
{
	return Values.Num() >= 3
		&& Values.FindIndex(Values[0]) == 0
		&& Values.FindIndex(Values[1]) == 1
		&& Values.FindIndex(Values[2]) == 0;
}

bool ReadIndexAccessReadsAndWritesUObject(const TArray<UObject>& Values)
{
	return Values.Num() == 3
		&& Values[0] != nullptr && Values[1] != nullptr && Values[2] != nullptr
		&& Values[0] != Values[1] && Values[1] != Values[2] && Values[0] != Values[2];
}

bool ReadLastValidIndexUObject(const TArray<UObject>& Values)
{
	return Values.Num() == 3 && Values.Last() == Values[2] && Values.Last(1) == Values[1] && Values.Last(2) == Values[0];
}

bool ReadNumCountsElementsUObject(const TArray<UObject>& Values)
{
	return Values.Num() == 3
		&& Values[0] != nullptr && Values[1] != nullptr && Values[2] != nullptr
		&& Values[0] != Values[1] && Values[1] != Values[2] && Values[0] != Values[2];
}

bool ReadShufflePreservesMembershipUObject(const TArray<UObject>& Values)
{
	return Values.Num() == 3
		&& Values[0] != nullptr && Values[1] != nullptr && Values[2] != nullptr;
}

bool ReadSwapElementsUObject(const TArray<UObject>& Values)
{
	return Values.Num() == 3
		&& Values[0] != nullptr && Values[1] != nullptr && Values[2] != nullptr
		&& Values[0] != Values[1] && Values[1] != Values[2] && Values[0] != Values[2];
}

bool ShufflePreservesMembershipUObject()
{
	TArray<UObject> Values;
	UObject First = NewObject(GetTransientPackage(), UTArrayTestItem::StaticClass(), FName("Shuffle_First"), true);
	UObject Second = NewObject(GetTransientPackage(), UTArrayTestItem::StaticClass(), FName("Shuffle_Second"), true);
	UObject Third = NewObject(GetTransientPackage(), UTArrayTestItem::StaticClass(), FName("Shuffle_Third"), true);
	Values.Add(First);
	Values.Add(Second);
	Values.Add(Third);
	Values.Shuffle();
	return Values.Num() == 3 && Values.Contains(First) && Values.Contains(Second) && Values.Contains(Third);
}

bool SwapElementsUObject()
{
	TArray<UObject> Values;
	UObject First = NewObject(GetTransientPackage(), UTArrayTestItem::StaticClass(), FName("SwapElements_First"), true);
	UObject Second = NewObject(GetTransientPackage(), UTArrayTestItem::StaticClass(), FName("SwapElements_Second"), true);
	UObject Third = NewObject(GetTransientPackage(), UTArrayTestItem::StaticClass(), FName("SwapElements_Third"), true);
	Values.Add(First);
	Values.Add(Second);
	Values.Add(Third);
	Values.Swap(0, 2);
	Values.Swap(1, 1);
	return Values[0] == Third && Values[2] == First && Values[1] == Second && Values.Num() == 3;
}

bool Verify_UObjectOrderAndQuery()
{
	if (!ContainsReportsMembershipUObject()) return false;
	if (!FindIndexReturnsFirstOrMinusOneUObject()) return false;
	if (!IndexAccessReadsAndWritesUObject()) return false;
	if (!LastValidIndexUObject()) return false;
	if (!NumCountsElementsUObject()) return false;
	if (!ShufflePreservesMembershipUObject()) return false;
	if (!SwapElementsUObject()) return false;
	TArray<UObject> Arr_ContainsReportsMembershipUObject;
	FillByContainsReportsMembershipUObject(Arr_ContainsReportsMembershipUObject);
	if (!ReadContainsReportsMembershipUObject(Arr_ContainsReportsMembershipUObject)) return false;
	MutateContainsReportsMembershipUObject(Arr_ContainsReportsMembershipUObject);
	TArray<UObject> Arr_FindIndexReturnsFirstOrMinusOneUObject;
	FillByFindIndexReturnsFirstOrMinusOneUObject(Arr_FindIndexReturnsFirstOrMinusOneUObject);
	if (!ReadFindIndexReturnsFirstOrMinusOneUObject(Arr_FindIndexReturnsFirstOrMinusOneUObject)) return false;
	MutateFindIndexReturnsFirstOrMinusOneUObject(Arr_FindIndexReturnsFirstOrMinusOneUObject);
	TArray<UObject> Arr_IndexAccessReadsAndWritesUObject;
	FillByIndexAccessReadsAndWritesUObject(Arr_IndexAccessReadsAndWritesUObject);
	if (!ReadIndexAccessReadsAndWritesUObject(Arr_IndexAccessReadsAndWritesUObject)) return false;
	MutateIndexAccessReadsAndWritesUObject(Arr_IndexAccessReadsAndWritesUObject);
	TArray<UObject> Arr_LastValidIndexUObject;
	FillByLastValidIndexUObject(Arr_LastValidIndexUObject);
	if (!ReadLastValidIndexUObject(Arr_LastValidIndexUObject)) return false;
	MutateLastValidIndexUObject(Arr_LastValidIndexUObject);
	TArray<UObject> Arr_NumCountsElementsUObject;
	FillByNumCountsElementsUObject(Arr_NumCountsElementsUObject);
	if (!ReadNumCountsElementsUObject(Arr_NumCountsElementsUObject)) return false;
	MutateNumCountsElementsUObject(Arr_NumCountsElementsUObject);
	TArray<UObject> Arr_ShufflePreservesMembershipUObject;
	FillByShufflePreservesMembershipUObject(Arr_ShufflePreservesMembershipUObject);
	if (!ReadShufflePreservesMembershipUObject(Arr_ShufflePreservesMembershipUObject)) return false;
	MutateShufflePreservesMembershipUObject(Arr_ShufflePreservesMembershipUObject);
	TArray<UObject> Arr_SwapElementsUObject;
	FillBySwapElementsUObject(Arr_SwapElementsUObject);
	if (!ReadSwapElementsUObject(Arr_SwapElementsUObject)) return false;
	MutateSwapElementsUObject(Arr_SwapElementsUObject);
	return true;
}
/** @end */

/**
 * @begin UObjectCapacityCopyAndIterators
 * @summary TArray<UObject> construction, Reserve, Copy, MoveAssign, and iteration.
 */
bool ConstIteratorWalkUObject()
{
	UObject FirstObject = NewObject(GetTransientPackage(), UTArrayTestItem::StaticClass(), FName("ConstIteratorWalk_First"), true);
	UObject SecondObject = NewObject(GetTransientPackage(), UTArrayTestItem::StaticClass(), FName("ConstIteratorWalk_Second"), true);
	TArray<UObject> Values;
	Values.Add(FirstObject);
	Values.Add(SecondObject);
	const TArray<UObject> ConstValues = Values;
	TArrayConstIterator<UObject> ConstIterator = ConstValues.Iterator();
	const UObject& First = ConstIterator.Proceed();
	const UObject& Second = ConstIterator.Proceed();
	return First == FirstObject && Second == SecondObject && !ConstIterator.CanProceed;
}

bool CopyAssignUObject()
{
	UObject First = NewObject(GetTransientPackage(), UTArrayTestItem::StaticClass(), FName("CopyAssign_First"), true);
	UObject Second = NewObject(GetTransientPackage(), UTArrayTestItem::StaticClass(), FName("CopyAssign_Second"), true);
	UObject Third = NewObject(GetTransientPackage(), UTArrayTestItem::StaticClass(), FName("CopyAssign_Third"), true);
	TArray<UObject> Right;
	Right.Add(First);
	Right.Add(Second);
	TArray<UObject> Left;
	Left = Right;
	bool bCopiedEqual = Left.Num() == 2 && Left[0] == First && Left[1] == Second;
	Right.Add(Third);
	bool bCopyIndependent = Left.Num() == 2 && Right.Num() == 3 && Left[0] == First;
	return bCopiedEqual && bCopyIndependent;
}

bool CopyRangeUObject()
{
	UObject A = NewObject(GetTransientPackage(), UTArrayTestItem::StaticClass(), FName("CopyRange_A"), true);
	UObject B = NewObject(GetTransientPackage(), UTArrayTestItem::StaticClass(), FName("CopyRange_B"), true);
	UObject C = NewObject(GetTransientPackage(), UTArrayTestItem::StaticClass(), FName("CopyRange_C"), true);
	UObject D = NewObject(GetTransientPackage(), UTArrayTestItem::StaticClass(), FName("CopyRange_D"), true);
	TArray<UObject> Source;
	Source.Add(A);
	Source.Add(B);
	Source.Add(C);
	Source.Add(D);
	TArray<UObject> Dest;
	Dest.SetNum(3);
	Dest.Copy(Source, 1, 2);
	TArray<UObject> DestIndexed;
	DestIndexed.SetNum(4);
	DestIndexed.Copy(Source, 0, 2, 1);
	return Dest.Num() >= 2 && Dest[0] == B && Dest[1] == C && DestIndexed[1] == A && DestIndexed[2] == B;
}

bool EmptyConstructionUObject()
{
	TArray<UObject> Values;
	UObject Probe = NewObject(GetTransientPackage(), UTArrayTestItem::StaticClass(), FName("EmptyConstruction_Probe"), true);
	return Values.IsEmpty() && Values.Num() == 0 && !Values.Contains(Probe);
}

void FillByConstIteratorWalkUObject(TArray<UObject>& Result)
{
	Result.Add(NewObject(GetTransientPackage(), UTArrayTestItem::StaticClass(), FName("FillByConstIteratorWalk_0"), true));
	Result.Add(NewObject(GetTransientPackage(), UTArrayTestItem::StaticClass(), FName("FillByConstIteratorWalk_1"), true));
	TArrayIterator<UObject> Iterator = Result.Iterator();
	while (Iterator.CanProceed)
	{
		Iterator.Proceed();
	}
}

void FillByCopyAssignUObject(TArray<UObject>& Result)
{
	TArray<UObject> Source;
	Source.Add(NewObject(GetTransientPackage(), UTArrayTestItem::StaticClass(), FName("FillByCopyAssign_0"), true));
	Source.Add(NewObject(GetTransientPackage(), UTArrayTestItem::StaticClass(), FName("FillByCopyAssign_1"), true));
	Result = Source;
}

void FillByCopyRangeUObject(TArray<UObject>& Result)
{
	Result.Add(nullptr);
	Result.Add(nullptr);
	Result.Add(nullptr);
	TArray<UObject> Source;
	Source.Add(NewObject(GetTransientPackage(), UTArrayTestItem::StaticClass(), FName("FillByCopyRange_0"), true));
	Source.Add(NewObject(GetTransientPackage(), UTArrayTestItem::StaticClass(), FName("FillByCopyRange_1"), true));
	Result.Copy(Source, 0, 2, 1);
}

void FillByForEachElementUObject(TArray<UObject>& Result)
{
	TArray<UObject> Source;
	Source.Add(NewObject(GetTransientPackage(), UTArrayTestItem::StaticClass(), FName("FillByForEachElement_0"), true));
	Source.Add(NewObject(GetTransientPackage(), UTArrayTestItem::StaticClass(), FName("FillByForEachElement_1"), true));
	Source.Add(NewObject(GetTransientPackage(), UTArrayTestItem::StaticClass(), FName("FillByForEachElement_2"), true));
	for (UObject Value : Source)
	{
		Result.Add(Value);
	}
}

void FillByMoveAssignFromUObject(TArray<UObject>& Result)
{
	TArray<UObject> Source;
	Source.Add(NewObject(GetTransientPackage(), UTArrayTestItem::StaticClass(), FName("FillByMoveAssignFrom_0"), true));
	Source.Add(NewObject(GetTransientPackage(), UTArrayTestItem::StaticClass(), FName("FillByMoveAssignFrom_1"), true));
	Result.MoveAssignFrom(Source);
}

void FillByReserveGrowsMaxWithoutChangingNumUObject(TArray<UObject>& Result)
{
	Result.Reserve(32);
}

bool ForEachElementUObject()
{
	UObject First = NewObject(GetTransientPackage(), UTArrayTestItem::StaticClass(), FName("ForEachElement_First"), true);
	UObject Second = NewObject(GetTransientPackage(), UTArrayTestItem::StaticClass(), FName("ForEachElement_Second"), true);
	UObject Third = NewObject(GetTransientPackage(), UTArrayTestItem::StaticClass(), FName("ForEachElement_Third"), true);
	TArray<UObject> Values;
	Values.Add(First);
	Values.Add(Second);
	Values.Add(Third);
	int32 MutableCount = 0;
	for (UObject& Value : Values)
	{
		if (Value == Values[MutableCount])
		{
			MutableCount += 1;
		}
	}
	int32 ConstCount = 0;
	const TArray<UObject> ConstValues = Values;
	for (const UObject& Value : ConstValues)
	{
		ConstCount += 1;
	}
	int32 IndexedCount = 0;
	for (int Index = 0; Index < Values.Num(); ++Index)
	{
		UObject& Value = Values[Index];
		IndexedCount += Index + 1;
	}
	return MutableCount == 3 && ConstCount == 3 && IndexedCount == 6 && Values[0] == First;
}

bool MoveAssignFromUObject()
{
	UObject First = NewObject(GetTransientPackage(), UTArrayTestItem::StaticClass(), FName("MoveAssignFrom_First"), true);
	UObject Second = NewObject(GetTransientPackage(), UTArrayTestItem::StaticClass(), FName("MoveAssignFrom_Second"), true);
	UObject Keep = NewObject(GetTransientPackage(), UTArrayTestItem::StaticClass(), FName("MoveAssignFrom_Keep"), true);
	TArray<UObject> Source;
	Source.Add(First);
	Source.Add(Second);
	TArray<UObject> Destination;
	Destination.Add(Keep);
	Destination.MoveAssignFrom(Source);
	return Destination.Num() == 2 && Destination[0] == First && Destination[1] == Second && Source.IsEmpty() && Source.Num() == 0;
}

void MutateConstIteratorWalkUObject(TArray<UObject>& Values)
{
	TArrayIterator<UObject> Iterator = Values.Iterator();
	while (Iterator.CanProceed)
	{
		Iterator.Proceed();
	}
}

void MutateCopyAssignUObject(TArray<UObject>& Values)
{
	TArray<UObject> Source;
	Source.Add(NewObject(GetTransientPackage(), UTArrayTestItem::StaticClass(), FName("MutateCopyAssign_0"), true));
	Source.Add(NewObject(GetTransientPackage(), UTArrayTestItem::StaticClass(), FName("MutateCopyAssign_1"), true));
	Values = Source;
}

void MutateCopyRangeUObject(TArray<UObject>& Values)
{
	TArray<UObject> Source;
	Source.Add(NewObject(GetTransientPackage(), UTArrayTestItem::StaticClass(), FName("MutateCopyRange_0"), true));
	Source.Add(NewObject(GetTransientPackage(), UTArrayTestItem::StaticClass(), FName("MutateCopyRange_1"), true));
	Values.Copy(Source, 0, 2, 0);
}

void MutateForEachElementUObject(TArray<UObject>& Values)
{
	UObject Replacement = NewObject(GetTransientPackage(), UTArrayTestItem::StaticClass(), FName("MutateForEachElement_R"), true);
	for (UObject& Value : Values)
	{
		Value = Replacement;
	}
}

void MutateMoveAssignFromUObject(TArray<UObject>& Values)
{
	TArray<UObject> Source;
	Source.Add(NewObject(GetTransientPackage(), UTArrayTestItem::StaticClass(), FName("MutateMoveAssignFrom_0"), true));
	Source.Add(NewObject(GetTransientPackage(), UTArrayTestItem::StaticClass(), FName("MutateMoveAssignFrom_1"), true));
	Values.MoveAssignFrom(Source);
}

void MutateReserveGrowsMaxWithoutChangingNumUObject(TArray<UObject>& Values)
{
	Values.Reserve(100);
}

bool ReadConstIteratorWalkUObject(const TArray<UObject>& Values)
{
	TArrayConstIterator<UObject> ConstIterator = Values.Iterator();
	int32 Count = 0;
	while (ConstIterator.CanProceed)
	{
		const UObject& Value = ConstIterator.Proceed();
		if (Value != nullptr)
		{
			Count += 1;
		}
	}
	return Count == Values.Num();
}

bool ReadCopyAssignUObject(const TArray<UObject>& Values)
{
	return Values.Num() == 2 && Values[0] != nullptr && Values[1] != nullptr && Values[0] != Values[1];
}

bool ReadCopyRangeUObject(const TArray<UObject>& Values)
{
	return Values.Num() == 3 && Values[1] != nullptr && Values[2] != nullptr;
}

bool ReadForEachElementUObject(const TArray<UObject>& Values)
{
	int32 Count = 0;
	for (const UObject& Value : Values)
	{
		Count += 1;
	}
	return Count == 3;
}

bool ReadMoveAssignFromUObject(const TArray<UObject>& Values)
{
	return Values.Num() == 2 && Values[0] != nullptr && Values[1] != nullptr;
}

bool ReadReserveGrowsMaxWithoutChangingNumUObject(const TArray<UObject>& Values)
{
	return Values.Num() == 0 && Values.Max() >= 32 && Values.GetSlack() >= 32;
}

bool ReserveGrowsMaxWithoutChangingNumUObject()
{
	TArray<UObject> Values;
	Values.Reserve(100);
	if (Values.Num() != 0 || Values.Max() < 100 || Values.GetSlack() < 100)
	{
		return false;
	}

	for (int Index = 0; Index < 10; ++Index)
	{
		Values.Add(NewObject(GetTransientPackage(), UTArrayTestItem::StaticClass(), FName("ReserveGrowsMax_Item"), true));
	}
	return Values.Num() == 10 && Values[0] != nullptr && Values[9] != nullptr && Values.Max() >= 100;
}

bool Verify_UObjectCapacityCopyAndIterators()
{
	if (!ConstIteratorWalkUObject()) return false;
	if (!CopyAssignUObject()) return false;
	if (!CopyRangeUObject()) return false;
	if (!EmptyConstructionUObject()) return false;
	if (!ForEachElementUObject()) return false;
	if (!MoveAssignFromUObject()) return false;
	if (!ReserveGrowsMaxWithoutChangingNumUObject()) return false;
	TArray<UObject> Arr_ConstIteratorWalkUObject;
	FillByConstIteratorWalkUObject(Arr_ConstIteratorWalkUObject);
	if (!ReadConstIteratorWalkUObject(Arr_ConstIteratorWalkUObject)) return false;
	MutateConstIteratorWalkUObject(Arr_ConstIteratorWalkUObject);
	TArray<UObject> Arr_CopyAssignUObject;
	FillByCopyAssignUObject(Arr_CopyAssignUObject);
	if (!ReadCopyAssignUObject(Arr_CopyAssignUObject)) return false;
	MutateCopyAssignUObject(Arr_CopyAssignUObject);
	TArray<UObject> Arr_CopyRangeUObject;
	FillByCopyRangeUObject(Arr_CopyRangeUObject);
	if (!ReadCopyRangeUObject(Arr_CopyRangeUObject)) return false;
	MutateCopyRangeUObject(Arr_CopyRangeUObject);
	TArray<UObject> Arr_ForEachElementUObject;
	FillByForEachElementUObject(Arr_ForEachElementUObject);
	if (!ReadForEachElementUObject(Arr_ForEachElementUObject)) return false;
	MutateForEachElementUObject(Arr_ForEachElementUObject);
	TArray<UObject> Arr_MoveAssignFromUObject;
	FillByMoveAssignFromUObject(Arr_MoveAssignFromUObject);
	if (!ReadMoveAssignFromUObject(Arr_MoveAssignFromUObject)) return false;
	MutateMoveAssignFromUObject(Arr_MoveAssignFromUObject);
	TArray<UObject> Arr_ReserveGrowsMaxWithoutChangingNumUObject;
	FillByReserveGrowsMaxWithoutChangingNumUObject(Arr_ReserveGrowsMaxWithoutChangingNumUObject);
	if (!ReadReserveGrowsMaxWithoutChangingNumUObject(Arr_ReserveGrowsMaxWithoutChangingNumUObject)) return false;
	MutateReserveGrowsMaxWithoutChangingNumUObject(Arr_ReserveGrowsMaxWithoutChangingNumUObject);
	return true;
}
/** @end */

/**
 * @begin PropertiesAndStructs
 * @summary UPROPERTY TArrays, USTRUCTs containing arrays, and AActor UObject references.
 */
UCLASS()
class UTArrayPropertyHost : UObject
{
	UPROPERTY()
	TArray<int32> Ints;

	UPROPERTY()
	TArray<FString> Strings;

	UPROPERTY()
	TArray<FName> Names;

	UPROPERTY()
	TArray<FVector> Vectors;
}

bool ObjectProperty()
{
	UTArrayPropertyHost Host = Cast<UTArrayPropertyHost>(NewObject(GetTransientPackage(), UTArrayPropertyHost::StaticClass(), FName("TArrayProperty_Host"), true));
	if (Host == nullptr)
	{
		return false;
	}

	if (Host.Ints.Num() != 0 || Host.Strings.Num() != 0
		|| Host.Names.Num() != 0 || Host.Vectors.Num() != 0)
	{
		return false;
	}

	Host.Ints.Add(10);
	Host.Ints.Add(20);
	if (Host.Ints.Num() != 2 || Host.Ints[0] != 10 || Host.Ints[1] != 20)
	{
		return false;
	}

	Host.Strings.Add("alpha");
	Host.Strings.Add("beta");
	if (Host.Strings.Num() != 2 || Host.Strings[0] != "alpha" || Host.Strings[1] != "beta")
	{
		return false;
	}

	Host.Names.Add(FName("Player"));
	Host.Names.Add(FName("Enemy"));
	if (Host.Names.Num() != 2 || Host.Names[0] != FName("Player") || Host.Names[1] != FName("Enemy"))
	{
		return false;
	}

	Host.Vectors.Add(FVector(1.0f, 0.0f, 0.0f));
	Host.Vectors.Add(FVector(0.0f, 1.0f, 0.0f));
	return Host.Vectors.Num() == 2
		&& Host.Vectors[0].Equals(FVector(1.0f, 0.0f, 0.0f))
		&& Host.Vectors[1].Equals(FVector(0.0f, 1.0f, 0.0f));
}

bool Verify_PropertiesAndStructs()
{
	return ObjectProperty();
}
/** @end */

/**
 * @begin StructsContainingArrays
 * @summary USTRUCT holding TArray<int32> stored inside a UPROPERTY TArray on a UObject.
 * @topic IsolatedEngine
 */
USTRUCT()
struct FArrayPayload
{
	UPROPERTY()
	TArray<int32> Values;
}

UCLASS()
class UTArrayStructPayloadHost : UObject
{
	UPROPERTY()
	TArray<FArrayPayload> Payloads;
}

bool StructsContainingArrays()
{
	UTArrayStructPayloadHost Host = Cast<UTArrayStructPayloadHost>(NewObject(GetTransientPackage(), UTArrayStructPayloadHost::StaticClass(), FName("TArrayStructPayload_Host"), true));
	if (Host == nullptr)
	{
		return false;
	}

	if (Host.Payloads.Num() != 0)
	{
		return false;
	}

	FArrayPayload First;
	First.Values.Add(1);
	First.Values.Add(2);

	FArrayPayload Second;
	Second.Values.Add(10);
	Second.Values.Add(20);
	Second.Values.Add(30);

	Host.Payloads.Add(First);
	Host.Payloads.Add(Second);

	if (Host.Payloads.Num() != 2
		|| Host.Payloads[0].Values.Num() != 2
		|| Host.Payloads[1].Values.Num() != 3
		|| Host.Payloads[1].Values[0] != 10)
	{
		return false;
	}

	TArray<int32> CopiedFirstInner = Host.Payloads[0].Values;
	Host.Payloads[0].Values.Add(99);
	bool bOk = CopiedFirstInner.Num() == 2
		&& Host.Payloads[0].Values.Num() == 3
		&& Host.Payloads[0].Values[2] == 99
		&& CopiedFirstInner[0] == 1
		&& CopiedFirstInner[1] == 2;
	Host.Payloads.Empty();
	return bOk;
}

bool Verify_StructsContainingArrays()
{
	return StructsContainingArrays();
}
/** @end */

/**
 * @begin UObjectReferencesActor
 * @summary AActor subclass holding TArray<AActor> references with BeginPlay override.
 */
UCLASS()
class ATArrayUObjectReferencesActor : AActor
{
	UPROPERTY()
	TArray<AActor> ActorReferences;

	UPROPERTY()
	int ActorCount;

	UPROPERTY()
	bool bContainsSelf;

	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
		ActorReferences.Add(this);
		AActor Child1 = SpawnActor(AActor::StaticClass(), FVector::ZeroVector);
		AActor Child2 = SpawnActor(AActor::StaticClass(), FVector(100, 0, 0));
		ActorReferences.Add(Child1);
		ActorReferences.Add(Child2);
		ActorCount = ActorReferences.Num();
		bContainsSelf = ActorReferences.Contains(this);
		int SelfIndex = ActorReferences.FindIndex(this);
		if (SelfIndex != 0)
		{
			ActorCount = -1;
		}
	}
}

bool Verify_UObjectReferencesActor()
{
	return ATArrayUObjectReferencesActor::StaticClass() != nullptr;
}
/** @end */

/**
 * @begin MathStructArrays
 * @summary TArray of FLinearColor, FRotator, and FTransform values.
 */
void FillByFLinearColorArray(TArray<FLinearColor>& Result)
{
	Result.Add(FLinearColor::Red);
	Result.Add(FLinearColor(0.25f, 0.5f, 0.75f, 1.0f));
	Result.Add(FLinearColor::Blue);
}

void FillByFRotatorArray(TArray<FRotator>& Result)
{
	Result.Add(FRotator::ZeroRotator);
	Result.Add(FRotator(0.0f, 90.0f, 0.0f));
	Result.Add(FRotator(10.0f, 20.0f, 30.0f));
}

void FillByFTransformArray(TArray<FTransform>& Result)
{
	Result.Add(FTransform::Identity);
	Result.Add(FTransform(FVector(10.0f, 20.0f, 30.0f)));
	Result.Add(FTransform(FQuat::Identity, FVector(1.0f, 2.0f, 3.0f), FVector(2.0f, 3.0f, 4.0f)));
}

void MutateFLinearColorArray(TArray<FLinearColor>& Values)
{
	Values.Add(FLinearColor::Blue);
}

void MutateFRotatorArray(TArray<FRotator>& Values)
{
	Values.Add(FRotator(10.0f, 20.0f, 30.0f));
}

void MutateFTransformArray(TArray<FTransform>& Values)
{
	Values.Add(FTransform(FQuat::Identity, FVector(1.0f, 2.0f, 3.0f), FVector(2.0f, 3.0f, 4.0f)));
}

bool ReadFLinearColorArray(const TArray<FLinearColor>& Values)
{
	return Values.Num() == 3
		&& Values[0] == FLinearColor::Red
		&& Values[1].Equals(FLinearColor(0.25f, 0.5f, 0.75f, 1.0f), 0.001f)
		&& Values[2] == FLinearColor::Blue;
}

bool ReadFRotatorArray(const TArray<FRotator>& Values)
{
	return Values.Num() == 3
		&& Values[0].Equals(FRotator::ZeroRotator, 0.001f)
		&& Values[1].Equals(FRotator(0.0f, 90.0f, 0.0f), 0.001f)
		&& Values[2].Equals(FRotator(10.0f, 20.0f, 30.0f), 0.001f);
}

bool ReadFTransformArray(const TArray<FTransform>& Values)
{
	return Values.Num() == 3
		&& Values[0].Equals(FTransform::Identity, 0.001f)
		&& Values[1].GetLocation().Equals(FVector(10.0f, 20.0f, 30.0f), 0.001f)
		&& Values[2].GetScale3D().Equals(FVector(2.0f, 3.0f, 4.0f), 0.001f);
}

TArray<FLinearColor> ReturnFLinearColorArray()
{
	TArray<FLinearColor> Values;
	Values.Add(FLinearColor::Red);
	Values.Add(FLinearColor(0.25f, 0.5f, 0.75f, 1.0f));
	Values.Add(FLinearColor::Blue);
	return Values;
}

TArray<FRotator> ReturnFRotatorArray()
{
	TArray<FRotator> Values;
	Values.Add(FRotator::ZeroRotator);
	Values.Add(FRotator(0.0f, 90.0f, 0.0f));
	Values.Add(FRotator(10.0f, 20.0f, 30.0f));
	return Values;
}

TArray<FTransform> ReturnFTransformArray()
{
	TArray<FTransform> Values;
	Values.Add(FTransform::Identity);
	Values.Add(FTransform(FVector(10.0f, 20.0f, 30.0f)));
	Values.Add(FTransform(FQuat::Identity, FVector(1.0f, 2.0f, 3.0f), FVector(2.0f, 3.0f, 4.0f)));
	return Values;
}

bool Verify_MathStructArrays()
{
	TArray<FLinearColor> Arr_FLinearColorArray;
	FillByFLinearColorArray(Arr_FLinearColorArray);
	if (!ReadFLinearColorArray(Arr_FLinearColorArray)) return false;
	MutateFLinearColorArray(Arr_FLinearColorArray);
	TArray<FLinearColor> Ret_FLinearColorArray = ReturnFLinearColorArray();
	if (!ReadFLinearColorArray(Ret_FLinearColorArray)) return false;
	TArray<FRotator> Arr_FRotatorArray;
	FillByFRotatorArray(Arr_FRotatorArray);
	if (!ReadFRotatorArray(Arr_FRotatorArray)) return false;
	MutateFRotatorArray(Arr_FRotatorArray);
	TArray<FRotator> Ret_FRotatorArray = ReturnFRotatorArray();
	if (!ReadFRotatorArray(Ret_FRotatorArray)) return false;
	TArray<FTransform> Arr_FTransformArray;
	FillByFTransformArray(Arr_FTransformArray);
	if (!ReadFTransformArray(Arr_FTransformArray)) return false;
	MutateFTransformArray(Arr_FTransformArray);
	TArray<FTransform> Ret_FTransformArray = ReturnFTransformArray();
	if (!ReadFTransformArray(Ret_FTransformArray)) return false;
	return true;
}
/** @end */

/**
 * @begin NestedContainers
 * @summary Promoted non-UPROPERTY nested TArray, TMap, and TSet container cases.
 */
void NestedLocal()
{
	TArray<TArray<int>> Arr;
}

void NestedLocalDeep()
{
	TArray<TArray<TArray<int>>> Matrix;
}

void NestedParam(TArray<TArray<int>> Values)
{
}

TArray<TArray<int>> NestedReturn()
{
	TArray<TArray<int>> Result;
	return Result;
}

void OfMapsLocal()
{
	TArray<TMap<int, FString>> Rows;
}

void OfSetsLocal()
{
	TArray<TSet<int>> Rows;
}

bool Verify_NestedContainers()
{
	NestedLocal();
	NestedLocalDeep();
	TArray<TArray<int>> NestedArg;
	NestedParam(NestedArg);
	NestedReturn();
	OfMapsLocal();
	OfSetsLocal();
	return true;
}
/** @end */
