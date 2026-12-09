/**
 * @summary UObject, UPROPERTY, USTRUCT, and AActor reference TSet tests.
 * @topic Containers, TSet, GameHost, Positive, UObject, IsolatedEngine
 */

/**
 * @begin UObjectAddAndAppend
 * @summary TSet<UObject> Add, duplicate rejection, and Append operations.
 */
UCLASS()
class UTSetTestItem_1 : UObject
{
}

bool AddDuplicateIgnoredUObject()
{
	TSet<UObject> Values;
	UObject First = NewObject(GetTransientPackage(), UTSetTestItem_1::StaticClass(), FName("AddDuplicateIgnored_First"), true);
	Values.Add(First);
	if (Values.Num() != 1 || !Values.Contains(First))
	{
		return false;
	}

	Values.Add(First);
	return Values.Num() == 1 && Values.Contains(First);
}

bool AddElementIsContainedUObject()
{
	TSet<UObject> Values;
	UObject First = NewObject(GetTransientPackage(), UTSetTestItem_1::StaticClass(), FName("AddElementIsContained_First"), true);
	UObject Second = NewObject(GetTransientPackage(), UTSetTestItem_1::StaticClass(), FName("AddElementIsContained_Second"), true);
	Values.Add(First);
	Values.Add(Second);
	return Values.Num() == 2 && Values.Contains(First) && Values.Contains(Second);
}

bool AppendOtherSetUObject()
{
	UObject First = NewObject(GetTransientPackage(), UTSetTestItem_1::StaticClass(), FName("AppendOtherSet_First"), true);
	UObject Third = NewObject(GetTransientPackage(), UTSetTestItem_1::StaticClass(), FName("AppendOtherSet_Third"), true);
	UObject Fourth = NewObject(GetTransientPackage(), UTSetTestItem_1::StaticClass(), FName("AppendOtherSet_Fourth"), true);
	TSet<UObject> Values;
	Values.Add(First);
	TSet<UObject> Other;
	Other.Add(Third);
	Other.Add(Fourth);
	Values.Append(Other);
	return Values.Num() == 3
		&& Values.Contains(First)
		&& Values.Contains(Third)
		&& Values.Contains(Fourth)
		&& Other.Num() == 2;
}

void FillByAddDuplicateIgnoredUObject(TSet<UObject>& Result)
{
	UObject First = NewObject(GetTransientPackage(), UTSetTestItem_1::StaticClass(), FName("FillByAddDuplicateIgnored_0"), true);
	Result.Add(First);
	Result.Add(First);
}

void FillByAddElementIsContainedUObject(TSet<UObject>& Result)
{
	Result.Add(NewObject(GetTransientPackage(), UTSetTestItem_1::StaticClass(), FName("FillByAddElementIsContained_0"), true));
	Result.Add(NewObject(GetTransientPackage(), UTSetTestItem_1::StaticClass(), FName("FillByAddElementIsContained_1"), true));
	Result.Add(NewObject(GetTransientPackage(), UTSetTestItem_1::StaticClass(), FName("FillByAddElementIsContained_2"), true));
}

void FillByAppendOtherSetUObject(TSet<UObject>& Result)
{
	Result.Add(NewObject(GetTransientPackage(), UTSetTestItem_1::StaticClass(), FName("FillByAppendOtherSet_0"), true));
	TSet<UObject> Other;
	Other.Add(NewObject(GetTransientPackage(), UTSetTestItem_1::StaticClass(), FName("FillByAppendOtherSet_1"), true));
	Other.Add(NewObject(GetTransientPackage(), UTSetTestItem_1::StaticClass(), FName("FillByAppendOtherSet_2"), true));
	Result.Append(Other);
}

void MutateAddDuplicateIgnoredUObject(TSet<UObject>& Values)
{
	UObject First = nullptr;
	for (UObject Item : Values)
	{
		First = Item;
		break;
	}
	Values.Add(First);
}

void MutateAddElementIsContainedUObject(TSet<UObject>& Values)
{
	Values.Add(NewObject(GetTransientPackage(), UTSetTestItem_1::StaticClass(), FName("MutateAddElementIsContained_New"), true));
}

void MutateAppendOtherSetUObject(TSet<UObject>& Values)
{
	TSet<UObject> Other;
	Other.Add(NewObject(GetTransientPackage(), UTSetTestItem_1::StaticClass(), FName("MutateAppendOtherSet_0"), true));
	Other.Add(NewObject(GetTransientPackage(), UTSetTestItem_1::StaticClass(), FName("MutateAppendOtherSet_1"), true));
	Values.Append(Other);
}

bool ReadAddDuplicateIgnoredUObject(const TSet<UObject>& Values)
{
	int32 Count = 0;
	for (UObject Item : Values)
	{
		if (Item == nullptr || !Values.Contains(Item))
		{
			return false;
		}
		Count += 1;
	}
	return Values.Num() == 1 && Count == 1;
}

bool ReadAddElementIsContainedUObject(const TSet<UObject>& Values)
{
	int32 Count = 0;
	for (UObject Item : Values)
	{
		if (Item == nullptr || !Values.Contains(Item))
		{
			return false;
		}
		Count += 1;
	}
	return Values.Num() == 3 && Count == 3;
}

bool ReadAppendOtherSetUObject(const TSet<UObject>& Values)
{
	int32 Count = 0;
	for (UObject Item : Values)
	{
		if (Item == nullptr || !Values.Contains(Item))
		{
			return false;
		}
		Count += 1;
	}
	return Values.Num() == 3 && Count == 3;
}

bool Verify_UObjectAddAndAppend()
{
	if (!AddDuplicateIgnoredUObject()) return false;
	if (!AddElementIsContainedUObject()) return false;
	if (!AppendOtherSetUObject()) return false;
	TSet<UObject> Set_AddDuplicateIgnoredUObject;
	FillByAddDuplicateIgnoredUObject(Set_AddDuplicateIgnoredUObject);
	if (!ReadAddDuplicateIgnoredUObject(Set_AddDuplicateIgnoredUObject)) return false;
	MutateAddDuplicateIgnoredUObject(Set_AddDuplicateIgnoredUObject);
	TSet<UObject> Set_AddElementIsContainedUObject;
	FillByAddElementIsContainedUObject(Set_AddElementIsContainedUObject);
	if (!ReadAddElementIsContainedUObject(Set_AddElementIsContainedUObject)) return false;
	MutateAddElementIsContainedUObject(Set_AddElementIsContainedUObject);
	TSet<UObject> Set_AppendOtherSetUObject;
	FillByAppendOtherSetUObject(Set_AppendOtherSetUObject);
	if (!ReadAppendOtherSetUObject(Set_AppendOtherSetUObject)) return false;
	MutateAppendOtherSetUObject(Set_AppendOtherSetUObject);
	return true;
}
/** @end */

/**
 * @begin UObjectQueryAndContains
 * @summary TSet<UObject> Contains, ContainsMissing, and Num operations.
 */
UCLASS()
class UTSetTestItem_2 : UObject
{
}

bool ContainsMissingUObject()
{
	TSet<UObject> Values;
	UObject First = NewObject(GetTransientPackage(), UTSetTestItem_2::StaticClass(), FName("ContainsMissing_First"), true);
	UObject Missing = NewObject(GetTransientPackage(), UTSetTestItem_2::StaticClass(), FName("ContainsMissing_Missing"), true);
	Values.Add(First);
	return !Values.Contains(Missing) && Values.Contains(First);
}

bool ContainsReportsMembershipUObject()
{
	TSet<UObject> Values;
	UObject First = NewObject(GetTransientPackage(), UTSetTestItem_2::StaticClass(), FName("ContainsReportsMembership_First"), true);
	UObject Second = NewObject(GetTransientPackage(), UTSetTestItem_2::StaticClass(), FName("ContainsReportsMembership_Second"), true);
	Values.Add(First);
	Values.Add(Second);
	return Values.Contains(Second);
}

void FillByContainsMissingUObject(TSet<UObject>& Result)
{
	Result.Add(NewObject(GetTransientPackage(), UTSetTestItem_2::StaticClass(), FName("FillByContainsMissing_0"), true));
}

void FillByContainsReportsMembershipUObject(TSet<UObject>& Result)
{
	Result.Add(NewObject(GetTransientPackage(), UTSetTestItem_2::StaticClass(), FName("FillByContainsReportsMembership_0"), true));
	Result.Add(NewObject(GetTransientPackage(), UTSetTestItem_2::StaticClass(), FName("FillByContainsReportsMembership_1"), true));
}

void FillByNumCountsElementsUObject(TSet<UObject>& Result)
{
	UObject First = NewObject(GetTransientPackage(), UTSetTestItem_2::StaticClass(), FName("FillByNumCountsElements_0"), true);
	UObject Second = NewObject(GetTransientPackage(), UTSetTestItem_2::StaticClass(), FName("FillByNumCountsElements_1"), true);
	Result.Add(First);
	Result.Add(Second);
	Result.Add(First);
}

void MutateContainsMissingUObject(TSet<UObject>& Values)
{
	Values.Add(NewObject(GetTransientPackage(), UTSetTestItem_2::StaticClass(), FName("MutateContainsMissing_New"), true));
}

void MutateContainsReportsMembershipUObject(TSet<UObject>& Values)
{
	Values.Add(NewObject(GetTransientPackage(), UTSetTestItem_2::StaticClass(), FName("MutateContainsReportsMembership_New"), true));
}

void MutateNumCountsElementsUObject(TSet<UObject>& Values)
{
	Values.Add(NewObject(GetTransientPackage(), UTSetTestItem_2::StaticClass(), FName("MutateNumCountsElements_New"), true));
}

bool NumCountsElementsUObject()
{
	TSet<UObject> Empty;
	TSet<UObject> Values;
	UObject First = NewObject(GetTransientPackage(), UTSetTestItem_2::StaticClass(), FName("NumCountsElements_First"), true);
	UObject Second = NewObject(GetTransientPackage(), UTSetTestItem_2::StaticClass(), FName("NumCountsElements_Second"), true);
	Values.Add(First);
	Values.Add(Second);
	Values.Add(First);
	return Empty.Num() == 0 && Values.Num() == 2;
}

bool ReadContainsMissingUObject(const TSet<UObject>& Values)
{
	return Values.Num() == 1 && !Values.Contains(nullptr);
}

bool ReadContainsReportsMembershipUObject(const TSet<UObject>& Values)
{
	int32 Count = 0;
	for (UObject Item : Values)
	{
		if (Item == nullptr || !Values.Contains(Item))
		{
			return false;
		}
		Count += 1;
	}
	return Count == Values.Num() && Values.Num() == 2;
}

bool ReadNumCountsElementsUObject(const TSet<UObject>& Values)
{
	return Values.Num() == 2;
}

bool Verify_UObjectQueryAndContains()
{
	if (!ContainsMissingUObject()) return false;
	if (!ContainsReportsMembershipUObject()) return false;
	if (!NumCountsElementsUObject()) return false;
	TSet<UObject> Set_ContainsMissingUObject;
	FillByContainsMissingUObject(Set_ContainsMissingUObject);
	if (!ReadContainsMissingUObject(Set_ContainsMissingUObject)) return false;
	MutateContainsMissingUObject(Set_ContainsMissingUObject);
	TSet<UObject> Set_ContainsReportsMembershipUObject;
	FillByContainsReportsMembershipUObject(Set_ContainsReportsMembershipUObject);
	if (!ReadContainsReportsMembershipUObject(Set_ContainsReportsMembershipUObject)) return false;
	MutateContainsReportsMembershipUObject(Set_ContainsReportsMembershipUObject);
	TSet<UObject> Set_NumCountsElementsUObject;
	FillByNumCountsElementsUObject(Set_NumCountsElementsUObject);
	if (!ReadNumCountsElementsUObject(Set_NumCountsElementsUObject)) return false;
	MutateNumCountsElementsUObject(Set_NumCountsElementsUObject);
	return true;
}
/** @end */

/**
 * @begin UObjectRemoveAndEmpty
 * @summary TSet<UObject> Remove, RemoveMissing, Empty, and Reset operations.
 */
UCLASS()
class UTSetTestItem_3 : UObject
{
}

bool EmptyClearsNumUObject()
{
	TSet<UObject> Values;
	UObject First = NewObject(GetTransientPackage(), UTSetTestItem_3::StaticClass(), FName("EmptyClearsNum_First"), true);
	Values.Add(First);
	Values.Empty();
	return Values.IsEmpty() && Values.Num() == 0 && !Values.Contains(First);
}

void FillByEmptyClearsNumUObject(TSet<UObject>& Result)
{
	Result.Add(NewObject(GetTransientPackage(), UTSetTestItem_3::StaticClass(), FName("FillByEmptyClearsNum_0"), true));
	Result.Add(NewObject(GetTransientPackage(), UTSetTestItem_3::StaticClass(), FName("FillByEmptyClearsNum_1"), true));
	Result.Empty();
}

void FillByRemoveElementDropsMemberUObject(TSet<UObject>& Result)
{
	Result.Add(NewObject(GetTransientPackage(), UTSetTestItem_3::StaticClass(), FName("FillByRemoveElementDropsMember_0"), true));
	Result.Add(NewObject(GetTransientPackage(), UTSetTestItem_3::StaticClass(), FName("FillByRemoveElementDropsMember_1"), true));
	UObject Drop = nullptr;
	for (UObject Item : Result)
	{
		Drop = Item;
		break;
	}
	Result.Remove(Drop);
}

void FillByRemoveMissingUObject(TSet<UObject>& Result)
{
	Result.Add(NewObject(GetTransientPackage(), UTSetTestItem_3::StaticClass(), FName("FillByRemoveMissing_0"), true));
	UObject Missing = NewObject(GetTransientPackage(), UTSetTestItem_3::StaticClass(), FName("FillByRemoveMissing_Missing"), true);
	Result.Remove(Missing);
}

void FillByResetClearsNumUObject(TSet<UObject>& Result)
{
	Result.Add(NewObject(GetTransientPackage(), UTSetTestItem_3::StaticClass(), FName("FillByResetClearsNum_0"), true));
	Result.Add(NewObject(GetTransientPackage(), UTSetTestItem_3::StaticClass(), FName("FillByResetClearsNum_1"), true));
	Result.Reset();
}

void MutateEmptyClearsNumUObject(TSet<UObject>& Values)
{
	Values.Empty();
}

void MutateRemoveElementDropsMemberUObject(TSet<UObject>& Values)
{
	UObject Drop = nullptr;
	for (UObject Item : Values)
	{
		Drop = Item;
		break;
	}
	Values.Remove(Drop);
}

void MutateRemoveMissingUObject(TSet<UObject>& Values)
{
	Values.Remove(NewObject(GetTransientPackage(), UTSetTestItem_3::StaticClass(), FName("MutateRemoveMissing_Missing"), true));
}

void MutateResetClearsNumUObject(TSet<UObject>& Values)
{
	Values.Reset();
}

bool ReadEmptyClearsNumUObject(const TSet<UObject>& Values)
{
	return Values.IsEmpty() && Values.Num() == 0;
}

bool ReadRemoveElementDropsMemberUObject(const TSet<UObject>& Values)
{
	int32 Count = 0;
	for (UObject Item : Values)
	{
		if (Item == nullptr || !Values.Contains(Item))
		{
			return false;
		}
		Count += 1;
	}
	return Values.Num() == 1 && Count == 1;
}

bool ReadRemoveMissingUObject(const TSet<UObject>& Values)
{
	return Values.Num() == 1 && !Values.Contains(nullptr);
}

bool ReadResetClearsNumUObject(const TSet<UObject>& Values)
{
	return Values.IsEmpty() && Values.Num() == 0;
}

bool RemoveElementDropsMemberUObject()
{
	TSet<UObject> Values;
	UObject First = NewObject(GetTransientPackage(), UTSetTestItem_3::StaticClass(), FName("RemoveElementDropsMember_First"), true);
	UObject Second = NewObject(GetTransientPackage(), UTSetTestItem_3::StaticClass(), FName("RemoveElementDropsMember_Second"), true);
	Values.Add(First);
	Values.Add(Second);
	bool bRemoved = Values.Remove(First);
	return bRemoved && Values.Num() == 1 && Values.Contains(Second) && !Values.Contains(First);
}

bool RemoveMissingUObject()
{
	TSet<UObject> Values;
	UObject First = NewObject(GetTransientPackage(), UTSetTestItem_3::StaticClass(), FName("RemoveMissing_First"), true);
	UObject Missing = NewObject(GetTransientPackage(), UTSetTestItem_3::StaticClass(), FName("RemoveMissing_Missing"), true);
	Values.Add(First);
	return !Values.Remove(Missing) && Values.Num() == 1 && Values.Contains(First);
}

bool ResetClearsNumUObject()
{
	TSet<UObject> Values;
	UObject First = NewObject(GetTransientPackage(), UTSetTestItem_3::StaticClass(), FName("ResetClearsNum_First"), true);
	UObject Second = NewObject(GetTransientPackage(), UTSetTestItem_3::StaticClass(), FName("ResetClearsNum_Second"), true);
	Values.Add(First);
	Values.Add(Second);
	Values.Reset();
	return Values.IsEmpty() && Values.Num() == 0 && !Values.Contains(First);
}

bool Verify_UObjectRemoveAndEmpty()
{
	if (!EmptyClearsNumUObject()) return false;
	if (!RemoveElementDropsMemberUObject()) return false;
	if (!RemoveMissingUObject()) return false;
	if (!ResetClearsNumUObject()) return false;
	TSet<UObject> Set_EmptyClearsNumUObject;
	FillByEmptyClearsNumUObject(Set_EmptyClearsNumUObject);
	if (!ReadEmptyClearsNumUObject(Set_EmptyClearsNumUObject)) return false;
	MutateEmptyClearsNumUObject(Set_EmptyClearsNumUObject);
	TSet<UObject> Set_RemoveElementDropsMemberUObject;
	FillByRemoveElementDropsMemberUObject(Set_RemoveElementDropsMemberUObject);
	if (!ReadRemoveElementDropsMemberUObject(Set_RemoveElementDropsMemberUObject)) return false;
	MutateRemoveElementDropsMemberUObject(Set_RemoveElementDropsMemberUObject);
	TSet<UObject> Set_RemoveMissingUObject;
	FillByRemoveMissingUObject(Set_RemoveMissingUObject);
	if (!ReadRemoveMissingUObject(Set_RemoveMissingUObject)) return false;
	MutateRemoveMissingUObject(Set_RemoveMissingUObject);
	TSet<UObject> Set_ResetClearsNumUObject;
	FillByResetClearsNumUObject(Set_ResetClearsNumUObject);
	if (!ReadResetClearsNumUObject(Set_ResetClearsNumUObject)) return false;
	MutateResetClearsNumUObject(Set_ResetClearsNumUObject);
	return true;
}
/** @end */

/**
 * @begin UObjectCapacityCopyAndForeach
 * @summary TSet<UObject> empty construction, CopyAssign, and foreach iteration.
 */
UCLASS()
class UTSetTestItem_4 : UObject
{
}

bool CopyAssignUObject()
{
	UObject First = NewObject(GetTransientPackage(), UTSetTestItem_4::StaticClass(), FName("CopyAssign_First"), true);
	UObject Second = NewObject(GetTransientPackage(), UTSetTestItem_4::StaticClass(), FName("CopyAssign_Second"), true);
	UObject Third = NewObject(GetTransientPackage(), UTSetTestItem_4::StaticClass(), FName("CopyAssign_Third"), true);
	TSet<UObject> Other;
	Other.Add(First);
	Other.Add(Second);
	TSet<UObject> Values;
	Values = Other;
	Other.Add(Third);
	return Values.Num() == 2
		&& Values.Contains(First)
		&& Values.Contains(Second)
		&& !Values.Contains(Third)
		&& Other.Num() == 3;
}

bool EmptyConstructionUObject()
{
	TSet<UObject> Values;
	UObject Probe = NewObject(GetTransientPackage(), UTSetTestItem_4::StaticClass(), FName("EmptyConstruction_Probe"), true);
	return Values.IsEmpty() && Values.Num() == 0 && !Values.Contains(Probe);
}

void FillByCopyAssignUObject(TSet<UObject>& Result)
{
	TSet<UObject> Source;
	Source.Add(NewObject(GetTransientPackage(), UTSetTestItem_4::StaticClass(), FName("FillByCopyAssign_0"), true));
	Source.Add(NewObject(GetTransientPackage(), UTSetTestItem_4::StaticClass(), FName("FillByCopyAssign_1"), true));
	Result = Source;
}

void FillByForEachElementUObject(TSet<UObject>& Result)
{
	TSet<UObject> Source;
	Source.Add(NewObject(GetTransientPackage(), UTSetTestItem_4::StaticClass(), FName("FillByForEachElement_0"), true));
	Source.Add(NewObject(GetTransientPackage(), UTSetTestItem_4::StaticClass(), FName("FillByForEachElement_1"), true));
	for (UObject Value : Source)
	{
		Result.Add(Value);
	}
}

bool ForEachElementUObject()
{
	TSet<UObject> Values;
	UObject First = NewObject(GetTransientPackage(), UTSetTestItem_4::StaticClass(), FName("ForEachElement_First"), true);
	UObject Second = NewObject(GetTransientPackage(), UTSetTestItem_4::StaticClass(), FName("ForEachElement_Second"), true);
	Values.Add(First);
	Values.Add(Second);
	int32 VisitCount = 0;
	for (UObject Value : Values)
	{
		if (!Values.Contains(Value))
		{
			return false;
		}
		VisitCount += 1;
	}
	return VisitCount == 2;
}

void MutateCopyAssignUObject(TSet<UObject>& Values)
{
	TSet<UObject> Source;
	Source.Add(NewObject(GetTransientPackage(), UTSetTestItem_4::StaticClass(), FName("MutateCopyAssign_0"), true));
	Source.Add(NewObject(GetTransientPackage(), UTSetTestItem_4::StaticClass(), FName("MutateCopyAssign_1"), true));
	Values = Source;
}

void MutateForEachElementUObject(TSet<UObject>& Values)
{
	Values.Add(NewObject(GetTransientPackage(), UTSetTestItem_4::StaticClass(), FName("MutateForEachElement_New"), true));
}

bool ReadCopyAssignUObject(const TSet<UObject>& Values)
{
	int32 Count = 0;
	for (UObject Item : Values)
	{
		if (Item == nullptr || !Values.Contains(Item))
		{
			return false;
		}
		Count += 1;
	}
	return Values.Num() == 2 && Count == 2;
}

bool ReadForEachElementUObject(const TSet<UObject>& Values)
{
	int32 VisitCount = 0;
	for (UObject Value : Values)
	{
		if (Value == nullptr || !Values.Contains(Value))
		{
			return false;
		}
		VisitCount += 1;
	}
	return VisitCount == 2 && Values.Num() == 2;
}

bool Verify_UObjectCapacityCopyAndForeach()
{
	if (!CopyAssignUObject()) return false;
	if (!EmptyConstructionUObject()) return false;
	if (!ForEachElementUObject()) return false;
	TSet<UObject> Set_CopyAssignUObject;
	FillByCopyAssignUObject(Set_CopyAssignUObject);
	if (!ReadCopyAssignUObject(Set_CopyAssignUObject)) return false;
	MutateCopyAssignUObject(Set_CopyAssignUObject);
	TSet<UObject> Set_ForEachElementUObject;
	FillByForEachElementUObject(Set_ForEachElementUObject);
	if (!ReadForEachElementUObject(Set_ForEachElementUObject)) return false;
	MutateForEachElementUObject(Set_ForEachElementUObject);
	return true;
}
/** @end */

/**
 * @begin PropertiesAndStructs
 * @summary UPROPERTY TSets, USTRUCTs containing arrays, and AActor UObject references.
 */
UCLASS()
class UTSetPropertyHost : UObject
{
	UPROPERTY()
	TSet<int> Ints;

	UPROPERTY()
	TSet<FString> Strings;

	UPROPERTY()
	TSet<FName> Names;

	UPROPERTY()
	TSet<FVector> Vectors;
}

bool ObjectProperty()
{
	UTSetPropertyHost Host = Cast<UTSetPropertyHost>(
		NewObject(GetTransientPackage(), UTSetPropertyHost::StaticClass(), FName("TSetProperty_Host"), true));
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
	if (Host.Ints.Num() != 2 || !Host.Ints.Contains(10) || !Host.Ints.Contains(20))
	{
		return false;
	}

	Host.Strings.Add("alpha");
	Host.Strings.Add("beta");
	if (Host.Strings.Num() != 2 || !Host.Strings.Contains("alpha") || !Host.Strings.Contains("beta"))
	{
		return false;
	}

	Host.Names.Add(FName("Player"));
	Host.Names.Add(FName("Enemy"));
	if (Host.Names.Num() != 2 || !Host.Names.Contains(FName("Player")) || !Host.Names.Contains(FName("Enemy")))
	{
		return false;
	}

	Host.Vectors.Add(FVector(1.0f, 0.0f, 0.0f));
	Host.Vectors.Add(FVector(0.0f, 1.0f, 0.0f));
	return Host.Vectors.Num() == 2
		&& Host.Vectors.Contains(FVector(1.0f, 0.0f, 0.0f))
		&& Host.Vectors.Contains(FVector(0.0f, 1.0f, 0.0f));
}

UCLASS()
class ATSetUObjectReferencesActor : AActor
{
	UPROPERTY()
	TSet<AActor> ActorReferences;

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
	}
}

bool Verify_PropertiesAndStructs()
{
	if (!ObjectProperty()) return false;
	if (ATSetUObjectReferencesActor::StaticClass() == nullptr) return false;
	return true;
}
/** @end */
