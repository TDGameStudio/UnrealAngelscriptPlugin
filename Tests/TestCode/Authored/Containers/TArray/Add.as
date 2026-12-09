/**
 * @summary Pure value TArray Add, AddUnique, temporary, and aliased element tests.
 * @topic Containers, TArray, GameHost, Positive, JIT, Add
 */

/**
 * @begin AddAndOrder
 * @summary Add appends elements in insertion order across pure value types.
 */
bool AddAndOrder()
{
	TArray<int32> Values;
	Values.Add(10);
	Values.Add(20);
	return Values.Num() == 2 && Values[0] == 10 && Values[1] == 20;
}

bool AddAndOrderBool()
{
	TArray<bool> Values;
	Values.Add(false);
	Values.Add(true);
	return Values.Num() == 2 && Values[0] == false && Values[1] == true;
}

bool AddAndOrderFString()
{
	TArray<FString> Values;
	Values.Add("alpha");
	Values.Add("beta");
	return Values.Num() == 2 && Values[0] == "alpha" && Values[1] == "beta";
}

bool AddAndOrderFVector()
{
	TArray<FVector> Values;
	Values.Add(FVector(1.0f, 0.0f, 0.0f));
	Values.Add(FVector(0.0f, 1.0f, 0.0f));
	return Values.Num() == 2
		&& Values[0].Equals(FVector(1.0f, 0.0f, 0.0f))
		&& Values[1].Equals(FVector(0.0f, 1.0f, 0.0f));
}

bool AddAndOrderFloat()
{
	TArray<float> Values;
	Values.Add(10.0f);
	Values.Add(20.0f);
	return Values.Num() == 2 && Values[0] == 10.0f && Values[1] == 20.0f;
}

void FillByAdd(TArray<int32>& Result)
{
	Result.Add(10);
	Result.Add(20);
	Result.Add(30);
}

void FillByAddBool(TArray<bool>& Result)
{
	Result.Add(false);
	Result.Add(true);
	Result.Add(false);
}

void FillByAddFString(TArray<FString>& Result)
{
	Result.Add("alpha");
	Result.Add("beta");
	Result.Add("gamma");
}

void FillByAddFVector(TArray<FVector>& Result)
{
	Result.Add(FVector(1.0f, 0.0f, 0.0f));
	Result.Add(FVector(0.0f, 1.0f, 0.0f));
	Result.Add(FVector(0.0f, 0.0f, 1.0f));
}

void FillByAddFloat(TArray<float>& Result)
{
	Result.Add(10.0f);
	Result.Add(20.0f);
	Result.Add(30.0f);
}

bool ReadAddOrder(const TArray<int32>& Values)
{
	return Values.Num() == 3 && Values[0] == 10 && Values[1] == 20 && Values[2] == 30;
}

bool ReadAddOrderBool(const TArray<bool>& Values)
{
	return Values.Num() == 3 && Values[0] == false && Values[1] == true && Values[2] == false;
}

bool ReadAddOrderFString(const TArray<FString>& Values)
{
	return Values.Num() == 3 && Values[0] == "alpha" && Values[1] == "beta" && Values[2] == "gamma";
}

bool ReadAddOrderFVector(const TArray<FVector>& Values)
{
	return Values.Num() == 3
		&& Values[0].Equals(FVector(1.0f, 0.0f, 0.0f))
		&& Values[1].Equals(FVector(0.0f, 1.0f, 0.0f))
		&& Values[2].Equals(FVector(0.0f, 0.0f, 1.0f));
}

bool ReadAddOrderFloat(const TArray<float>& Values)
{
	return Values.Num() == 3 && Values[0] == 10.0f && Values[1] == 20.0f && Values[2] == 30.0f;
}

bool Verify_AddAndOrder()
{
	if (!AddAndOrder()) return false;
	if (!AddAndOrderBool()) return false;
	if (!AddAndOrderFString()) return false;
	if (!AddAndOrderFVector()) return false;
	if (!AddAndOrderFloat()) return false;
	TArray<int32> Arr_AddOrder;
	FillByAdd(Arr_AddOrder);
	if (!ReadAddOrder(Arr_AddOrder)) return false;
	TArray<bool> Arr_AddOrderBool;
	FillByAddBool(Arr_AddOrderBool);
	if (!ReadAddOrderBool(Arr_AddOrderBool)) return false;
	TArray<FString> Arr_AddOrderFString;
	FillByAddFString(Arr_AddOrderFString);
	if (!ReadAddOrderFString(Arr_AddOrderFString)) return false;
	TArray<FVector> Arr_AddOrderFVector;
	FillByAddFVector(Arr_AddOrderFVector);
	if (!ReadAddOrderFVector(Arr_AddOrderFVector)) return false;
	TArray<float> Arr_AddOrderFloat;
	FillByAddFloat(Arr_AddOrderFloat);
	if (!ReadAddOrderFloat(Arr_AddOrderFloat)) return false;
	return true;
}
/** @end */

/**
 * @begin AddUnique
 * @summary AddUnique inserts only distinct values across pure value types.
 */
bool AddUniqueRejectsDuplicate()
{
	TArray<int32> Values;
	Values.Add(1);
	bool bDuplicate = Values.AddUnique(1);
	bool bUnique = Values.AddUnique(4);
	return !bDuplicate && bUnique && Values.Num() == 2 && Values.Contains(4);
}

bool AddUniqueRejectsDuplicateBool()
{
	TArray<bool> Values;
	Values.Add(true);
	bool bDuplicate = Values.AddUnique(true);
	bool bUnique = Values.AddUnique(false);
	return !bDuplicate && bUnique && Values.Num() == 2 && Values.Contains(false);
}

bool AddUniqueRejectsDuplicateFString()
{
	TArray<FString> Values;
	Values.Add("alpha");
	bool bDuplicate = Values.AddUnique("alpha");
	bool bUnique = Values.AddUnique("gamma");
	return !bDuplicate && bUnique && Values.Num() == 2 && Values.Contains("gamma");
}

bool AddUniqueRejectsDuplicateFVector()
{
	TArray<FVector> Values;
	Values.Add(FVector(1.0f, 0.0f, 0.0f));
	bool bDuplicate = Values.AddUnique(FVector(1.0f, 0.0f, 0.0f));
	bool bUnique = Values.AddUnique(FVector(0.0f, 1.0f, 0.0f));
	return !bDuplicate && bUnique && Values.Num() == 2 && Values.Contains(FVector(0.0f, 1.0f, 0.0f));
}

bool AddUniqueRejectsDuplicateFloat()
{
	TArray<float> Values;
	Values.Add(1.0f);
	bool bDuplicate = Values.AddUnique(1.0f);
	bool bUnique = Values.AddUnique(4.0f);
	return !bDuplicate && bUnique && Values.Num() == 2 && Values.Contains(4.0f);
}

void FillByAddUniqueRejectsDuplicate(TArray<int32>& Result)
{
	Result.AddUnique(10);
	Result.AddUnique(20);
	Result.AddUnique(10);
	Result.AddUnique(30);
}

void FillByAddUniqueRejectsDuplicateBool(TArray<bool>& Result)
{
	Result.AddUnique(true);
	Result.AddUnique(false);
	Result.AddUnique(true);
}

void FillByAddUniqueRejectsDuplicateFString(TArray<FString>& Result)
{
	Result.AddUnique("alpha");
	Result.AddUnique("beta");
	Result.AddUnique("alpha");
	Result.AddUnique("gamma");
}

void FillByAddUniqueRejectsDuplicateFVector(TArray<FVector>& Result)
{
	Result.AddUnique(FVector(1.0f, 0.0f, 0.0f));
	Result.AddUnique(FVector(0.0f, 1.0f, 0.0f));
	Result.AddUnique(FVector(1.0f, 0.0f, 0.0f));
	Result.AddUnique(FVector(0.0f, 0.0f, 1.0f));
}

void FillByAddUniqueRejectsDuplicateFloat(TArray<float>& Result)
{
	Result.AddUnique(10.0f);
	Result.AddUnique(20.0f);
	Result.AddUnique(10.0f);
	Result.AddUnique(30.0f);
}

void MutateAddUniqueRejectsDuplicate(TArray<int32>& Values)
{
	Values.AddUnique(30);
	Values.AddUnique(20);
}

void MutateAddUniqueRejectsDuplicateBool(TArray<bool>& Values)
{
	Values.AddUnique(false);
	Values.AddUnique(true);
}

void MutateAddUniqueRejectsDuplicateFString(TArray<FString>& Values)
{
	Values.AddUnique("gamma");
	Values.AddUnique("beta");
}

void MutateAddUniqueRejectsDuplicateFVector(TArray<FVector>& Values)
{
	Values.AddUnique(FVector(0.0f, 0.0f, 1.0f));
	Values.AddUnique(FVector(0.0f, 1.0f, 0.0f));
}

void MutateAddUniqueRejectsDuplicateFloat(TArray<float>& Values)
{
	Values.AddUnique(30.0f);
	Values.AddUnique(20.0f);
}

bool ReadAddUniqueRejectsDuplicate(const TArray<int32>& Values)
{
	return Values.Num() == 3 && Values[0] == 10 && Values[1] == 20 && Values[2] == 30;
}

bool ReadAddUniqueRejectsDuplicateBool(const TArray<bool>& Values)
{
	return Values.Num() == 2 && Values[0] == true && Values[1] == false;
}

bool ReadAddUniqueRejectsDuplicateFString(const TArray<FString>& Values)
{
	return Values.Num() == 3 && Values[0] == "alpha" && Values[1] == "beta" && Values[2] == "gamma";
}

bool ReadAddUniqueRejectsDuplicateFVector(const TArray<FVector>& Values)
{
	return Values.Num() == 3
		&& Values[0].Equals(FVector(1.0f, 0.0f, 0.0f))
		&& Values[1].Equals(FVector(0.0f, 1.0f, 0.0f))
		&& Values[2].Equals(FVector(0.0f, 0.0f, 1.0f));
}

bool ReadAddUniqueRejectsDuplicateFloat(const TArray<float>& Values)
{
	return Values.Num() == 3 && Values[0] == 10.0f && Values[1] == 20.0f && Values[2] == 30.0f;
}

bool Verify_AddUnique()
{
	if (!AddUniqueRejectsDuplicate()) return false;
	if (!AddUniqueRejectsDuplicateBool()) return false;
	if (!AddUniqueRejectsDuplicateFString()) return false;
	if (!AddUniqueRejectsDuplicateFVector()) return false;
	if (!AddUniqueRejectsDuplicateFloat()) return false;
	TArray<int32> Arr_AddUniqueRejectsDuplicate;
	FillByAddUniqueRejectsDuplicate(Arr_AddUniqueRejectsDuplicate);
	if (!ReadAddUniqueRejectsDuplicate(Arr_AddUniqueRejectsDuplicate)) return false;
	MutateAddUniqueRejectsDuplicate(Arr_AddUniqueRejectsDuplicate);
	TArray<bool> Arr_AddUniqueRejectsDuplicateBool;
	FillByAddUniqueRejectsDuplicateBool(Arr_AddUniqueRejectsDuplicateBool);
	if (!ReadAddUniqueRejectsDuplicateBool(Arr_AddUniqueRejectsDuplicateBool)) return false;
	MutateAddUniqueRejectsDuplicateBool(Arr_AddUniqueRejectsDuplicateBool);
	TArray<FString> Arr_AddUniqueRejectsDuplicateFString;
	FillByAddUniqueRejectsDuplicateFString(Arr_AddUniqueRejectsDuplicateFString);
	if (!ReadAddUniqueRejectsDuplicateFString(Arr_AddUniqueRejectsDuplicateFString)) return false;
	MutateAddUniqueRejectsDuplicateFString(Arr_AddUniqueRejectsDuplicateFString);
	TArray<FVector> Arr_AddUniqueRejectsDuplicateFVector;
	FillByAddUniqueRejectsDuplicateFVector(Arr_AddUniqueRejectsDuplicateFVector);
	if (!ReadAddUniqueRejectsDuplicateFVector(Arr_AddUniqueRejectsDuplicateFVector)) return false;
	MutateAddUniqueRejectsDuplicateFVector(Arr_AddUniqueRejectsDuplicateFVector);
	TArray<float> Arr_AddUniqueRejectsDuplicateFloat;
	FillByAddUniqueRejectsDuplicateFloat(Arr_AddUniqueRejectsDuplicateFloat);
	if (!ReadAddUniqueRejectsDuplicateFloat(Arr_AddUniqueRejectsDuplicateFloat)) return false;
	MutateAddUniqueRejectsDuplicateFloat(Arr_AddUniqueRejectsDuplicateFloat);
	return true;
}
/** @end */

/**
 * @begin AddFromTemporaryAndAlias
 * @summary Add accepts temporary values and self-aliased element copies.
 */
void AddAliasedElement()
{
	TArray<int32> Values;
	Values.Add(10);
	Values.Add(Values[0]);
}

bool AddFromTemporary()
{
	TArray<int32> Values;
	Values.Add(10);
	int32 Copy = Values[0];
	Values.Add(Copy);
	return Values.Num() == 2 && Values[0] == 10 && Values[1] == 10;
}

bool Verify_AddFromTemporaryAndAlias()
{
	AddAliasedElement();
	if (!AddFromTemporary()) return false;
	return true;
}
/** @end */
