/**
 * @summary Pure value TArray Append and Insert tests.
 * @topic Containers, TArray, GameHost, Positive, JIT, AppendAndInsert
 */

/**
 * @begin AppendOtherArray
 * @summary Append concatenates elements from another array across pure value types.
 */
bool AppendOtherArray()
{
	TArray<int32> Values;
	Values.Add(1);
	TArray<int32> Other;
	Other.Add(2);
	Other.Add(3);
	Values.Append(Other);
	TArray<int32> EmptyOther;
	Values.Append(EmptyOther);
	return Values.Num() == 3 && Values[1] == 2 && Values[2] == 3 && Other.Num() == 2;
}

bool AppendOtherArrayBool()
{
	TArray<bool> Values;
	Values.Add(false);
	TArray<bool> Other;
	Other.Add(true);
	Other.Add(false);
	Values.Append(Other);
	TArray<bool> EmptyOther;
	Values.Append(EmptyOther);
	return Values.Num() == 3 && Values[1] == true && Values[2] == false && Other.Num() == 2;
}

bool AppendOtherArrayFString()
{
	TArray<FString> Values;
	Values.Add("alpha");
	TArray<FString> Other;
	Other.Add("beta");
	Other.Add("gamma");
	Values.Append(Other);
	TArray<FString> EmptyOther;
	Values.Append(EmptyOther);
	return Values.Num() == 3 && Values[1] == "beta" && Values[2] == "gamma" && Other.Num() == 2;
}

bool AppendOtherArrayFVector()
{
	TArray<FVector> Values;
	Values.Add(FVector(1.0f, 0.0f, 0.0f));
	TArray<FVector> Other;
	Other.Add(FVector(0.0f, 1.0f, 0.0f));
	Other.Add(FVector(0.0f, 0.0f, 1.0f));
	Values.Append(Other);
	TArray<FVector> EmptyOther;
	Values.Append(EmptyOther);
	return Values.Num() == 3
		&& Values[1].Equals(FVector(0.0f, 1.0f, 0.0f))
		&& Values[2].Equals(FVector(0.0f, 0.0f, 1.0f))
		&& Other.Num() == 2;
}

bool AppendOtherArrayFloat()
{
	TArray<float> Values;
	Values.Add(1.0f);
	TArray<float> Other;
	Other.Add(2.0f);
	Other.Add(3.0f);
	Values.Append(Other);
	TArray<float> EmptyOther;
	Values.Append(EmptyOther);
	return Values.Num() == 3 && Values[1] == 2.0f && Values[2] == 3.0f && Other.Num() == 2;
}

void FillByAppendOtherArray(TArray<int32>& Result)
{
	Result.Add(10);
	TArray<int32> Other;
	Other.Add(20);
	Other.Add(30);
	Result.Append(Other);
}

void FillByAppendOtherArrayBool(TArray<bool>& Result)
{
	Result.Add(false);
	TArray<bool> Other;
	Other.Add(true);
	Other.Add(false);
	Result.Append(Other);
}

void FillByAppendOtherArrayFString(TArray<FString>& Result)
{
	Result.Add("alpha");
	TArray<FString> Other;
	Other.Add("beta");
	Other.Add("gamma");
	Result.Append(Other);
}

void FillByAppendOtherArrayFVector(TArray<FVector>& Result)
{
	Result.Add(FVector(1.0f, 0.0f, 0.0f));
	TArray<FVector> Other;
	Other.Add(FVector(0.0f, 1.0f, 0.0f));
	Other.Add(FVector(0.0f, 0.0f, 1.0f));
	Result.Append(Other);
}

void FillByAppendOtherArrayFloat(TArray<float>& Result)
{
	Result.Add(10.0f);
	TArray<float> Other;
	Other.Add(20.0f);
	Other.Add(30.0f);
	Result.Append(Other);
}

void MutateAppendOtherArray(TArray<int32>& Values)
{
	TArray<int32> Other;
	Other.Add(20);
	Other.Add(30);
	Values.Append(Other);
}

void MutateAppendOtherArrayBool(TArray<bool>& Values)
{
	TArray<bool> Other;
	Other.Add(true);
	Other.Add(false);
	Values.Append(Other);
}

void MutateAppendOtherArrayFString(TArray<FString>& Values)
{
	TArray<FString> Other;
	Other.Add("beta");
	Other.Add("gamma");
	Values.Append(Other);
}

void MutateAppendOtherArrayFVector(TArray<FVector>& Values)
{
	TArray<FVector> Other;
	Other.Add(FVector(0.0f, 1.0f, 0.0f));
	Other.Add(FVector(0.0f, 0.0f, 1.0f));
	Values.Append(Other);
}

void MutateAppendOtherArrayFloat(TArray<float>& Values)
{
	TArray<float> Other;
	Other.Add(20.0f);
	Other.Add(30.0f);
	Values.Append(Other);
}

bool ReadAppendOtherArray(const TArray<int32>& Values)
{
	return Values.Num() == 3 && Values[0] == 10 && Values[1] == 20 && Values[2] == 30;
}

bool ReadAppendOtherArrayBool(const TArray<bool>& Values)
{
	return Values.Num() == 3 && Values[0] == false && Values[1] == true && Values[2] == false;
}

bool ReadAppendOtherArrayFString(const TArray<FString>& Values)
{
	return Values.Num() == 3 && Values[0] == "alpha" && Values[1] == "beta" && Values[2] == "gamma";
}

bool ReadAppendOtherArrayFVector(const TArray<FVector>& Values)
{
	return Values.Num() == 3
		&& Values[0].Equals(FVector(1.0f, 0.0f, 0.0f))
		&& Values[1].Equals(FVector(0.0f, 1.0f, 0.0f))
		&& Values[2].Equals(FVector(0.0f, 0.0f, 1.0f));
}

bool ReadAppendOtherArrayFloat(const TArray<float>& Values)
{
	return Values.Num() == 3 && Values[0] == 10.0f && Values[1] == 20.0f && Values[2] == 30.0f;
}

bool Verify_AppendOtherArray()
{
	if (!AppendOtherArray()) return false;
	if (!AppendOtherArrayBool()) return false;
	if (!AppendOtherArrayFString()) return false;
	if (!AppendOtherArrayFVector()) return false;
	if (!AppendOtherArrayFloat()) return false;
	TArray<int32> Arr_AppendOtherArray;
	FillByAppendOtherArray(Arr_AppendOtherArray);
	if (!ReadAppendOtherArray(Arr_AppendOtherArray)) return false;
	MutateAppendOtherArray(Arr_AppendOtherArray);
	TArray<bool> Arr_AppendOtherArrayBool;
	FillByAppendOtherArrayBool(Arr_AppendOtherArrayBool);
	if (!ReadAppendOtherArrayBool(Arr_AppendOtherArrayBool)) return false;
	MutateAppendOtherArrayBool(Arr_AppendOtherArrayBool);
	TArray<FString> Arr_AppendOtherArrayFString;
	FillByAppendOtherArrayFString(Arr_AppendOtherArrayFString);
	if (!ReadAppendOtherArrayFString(Arr_AppendOtherArrayFString)) return false;
	MutateAppendOtherArrayFString(Arr_AppendOtherArrayFString);
	TArray<FVector> Arr_AppendOtherArrayFVector;
	FillByAppendOtherArrayFVector(Arr_AppendOtherArrayFVector);
	if (!ReadAppendOtherArrayFVector(Arr_AppendOtherArrayFVector)) return false;
	MutateAppendOtherArrayFVector(Arr_AppendOtherArrayFVector);
	TArray<float> Arr_AppendOtherArrayFloat;
	FillByAppendOtherArrayFloat(Arr_AppendOtherArrayFloat);
	if (!ReadAppendOtherArrayFloat(Arr_AppendOtherArrayFloat)) return false;
	MutateAppendOtherArrayFloat(Arr_AppendOtherArrayFloat);
	return true;
}
/** @end */

/**
 * @begin AppendWithAdd
 * @summary AppendWithAdd appends elements onto existing arrays across pure value types.
 */
void AppendWithAdd(TArray<int32>& Values)
{
	Values.Add(30);
}

void AppendWithAddBool(TArray<bool>& Values)
{
	Values.Add(false);
}

void AppendWithAddFString(TArray<FString>& Values)
{
	Values.Add("gamma");
}

void AppendWithAddFVector(TArray<FVector>& Values)
{
	Values.Add(FVector(0.0f, 0.0f, 1.0f));
}

void AppendWithAddFloat(TArray<float>& Values)
{
	Values.Add(30.0f);
}

bool Verify_AppendWithAdd()
{
	TArray<int32> Arr_AppendWithAdd;
	AppendWithAdd(Arr_AppendWithAdd);
	if (Arr_AppendWithAdd.Num() != 1) return false;
	TArray<bool> Arr_AppendWithAddBool;
	AppendWithAddBool(Arr_AppendWithAddBool);
	if (Arr_AppendWithAddBool.Num() != 1) return false;
	TArray<FString> Arr_AppendWithAddFString;
	AppendWithAddFString(Arr_AppendWithAddFString);
	if (Arr_AppendWithAddFString.Num() != 1) return false;
	TArray<FVector> Arr_AppendWithAddFVector;
	AppendWithAddFVector(Arr_AppendWithAddFVector);
	if (Arr_AppendWithAddFVector.Num() != 1) return false;
	TArray<float> Arr_AppendWithAddFloat;
	AppendWithAddFloat(Arr_AppendWithAddFloat);
	if (Arr_AppendWithAddFloat.Num() != 1) return false;
	return true;
}
/** @end */

/**
 * @begin InsertShiftsFollowing
 * @summary Insert places an element at index and shifts trailing elements.
 */
void FillByInsertShiftsFollowing(TArray<int32>& Result)
{
	Result.Add(10);
	Result.Add(20);
	Result.Add(30);
	Result.Insert(15, 1);
}

void FillByInsertShiftsFollowingBool(TArray<bool>& Result)
{
	Result.Add(false);
	Result.Add(true);
	Result.Add(false);
	Result.Insert(true, 1);
}

void FillByInsertShiftsFollowingFString(TArray<FString>& Result)
{
	Result.Add("alpha");
	Result.Add("gamma");
	Result.Add("delta");
	Result.Insert("beta", 1);
}

void FillByInsertShiftsFollowingFVector(TArray<FVector>& Result)
{
	Result.Add(FVector(1.0f, 0.0f, 0.0f));
	Result.Add(FVector(0.0f, 0.0f, 1.0f));
	Result.Add(FVector(1.0f, 1.0f, 0.0f));
	Result.Insert(FVector(0.0f, 1.0f, 0.0f), 1);
}

void FillByInsertShiftsFollowingFloat(TArray<float>& Result)
{
	Result.Add(10.0f);
	Result.Add(20.0f);
	Result.Add(30.0f);
	Result.Insert(15.0f, 1);
}

bool InsertShiftsFollowing()
{
	TArray<int32> Values;
	Values.Add(1);
	Values.Add(3);
	Values.Insert(9, 1);
	bool bInsertedAtOne = Values.Num() == 3 && Values[0] == 1 && Values[1] == 9 && Values[2] == 3;
	Values.Insert(0);
	return bInsertedAtOne && Values[0] == 0 && Values.Num() == 4;
}

bool InsertShiftsFollowingBool()
{
	TArray<bool> Values;
	Values.Add(false);
	Values.Add(true);
	Values.Insert(true, 1);
	bool bInsertedAtOne = Values.Num() == 3 && Values[0] == false && Values[1] == true && Values[2] == true;
	Values.Insert(false);
	return bInsertedAtOne && Values[0] == false && Values.Num() == 4;
}

bool InsertShiftsFollowingFString()
{
	TArray<FString> Values;
	Values.Add("alpha");
	Values.Add("gamma");
	Values.Insert("beta", 1);
	bool bInsertedAtOne = Values.Num() == 3 && Values[0] == "alpha" && Values[1] == "beta" && Values[2] == "gamma";
	Values.Insert("head");
	return bInsertedAtOne && Values[0] == "head" && Values.Num() == 4;
}

bool InsertShiftsFollowingFVector()
{
	TArray<FVector> Values;
	Values.Add(FVector(1.0f, 0.0f, 0.0f));
	Values.Add(FVector(0.0f, 0.0f, 1.0f));
	Values.Insert(FVector(0.0f, 1.0f, 0.0f), 1);
	bool bInsertedAtOne = Values.Num() == 3
		&& Values[0].Equals(FVector(1.0f, 0.0f, 0.0f))
		&& Values[1].Equals(FVector(0.0f, 1.0f, 0.0f))
		&& Values[2].Equals(FVector(0.0f, 0.0f, 1.0f));
	Values.Insert(FVector(0.0f, 0.0f, 0.0f));
	return bInsertedAtOne && Values[0].Equals(FVector(0.0f, 0.0f, 0.0f)) && Values.Num() == 4;
}

bool InsertShiftsFollowingFloat()
{
	TArray<float> Values;
	Values.Add(1.0f);
	Values.Add(3.0f);
	Values.Insert(9.0f, 1);
	bool bInsertedAtOne = Values.Num() == 3 && Values[0] == 1.0f && Values[1] == 9.0f && Values[2] == 3.0f;
	Values.Insert(0.0f);
	return bInsertedAtOne && Values[0] == 0.0f && Values.Num() == 4;
}

void MutateInsertShiftsFollowing(TArray<int32>& Values)
{
	Values.Insert(15, 1);
}

void MutateInsertShiftsFollowingBool(TArray<bool>& Values)
{
	Values.Insert(true, 1);
}

void MutateInsertShiftsFollowingFString(TArray<FString>& Values)
{
	Values.Insert("beta", 1);
}

void MutateInsertShiftsFollowingFVector(TArray<FVector>& Values)
{
	Values.Insert(FVector(0.0f, 1.0f, 0.0f), 1);
}

void MutateInsertShiftsFollowingFloat(TArray<float>& Values)
{
	Values.Insert(15.0f, 1);
}

bool ReadInsertShiftsFollowing(const TArray<int32>& Values)
{
	return Values.Num() == 4 && Values[0] == 10 && Values[1] == 15 && Values[2] == 20 && Values[3] == 30;
}

bool ReadInsertShiftsFollowingBool(const TArray<bool>& Values)
{
	return Values.Num() == 4 && Values[0] == false && Values[1] == true && Values[2] == true && Values[3] == false;
}

bool ReadInsertShiftsFollowingFString(const TArray<FString>& Values)
{
	return Values.Num() == 4 && Values[0] == "alpha" && Values[1] == "beta" && Values[2] == "gamma" && Values[3] == "delta";
}

bool ReadInsertShiftsFollowingFVector(const TArray<FVector>& Values)
{
	return Values.Num() == 4
		&& Values[0].Equals(FVector(1.0f, 0.0f, 0.0f))
		&& Values[1].Equals(FVector(0.0f, 1.0f, 0.0f))
		&& Values[2].Equals(FVector(0.0f, 0.0f, 1.0f))
		&& Values[3].Equals(FVector(1.0f, 1.0f, 0.0f));
}

bool ReadInsertShiftsFollowingFloat(const TArray<float>& Values)
{
	return Values.Num() == 4 && Values[0] == 10.0f && Values[1] == 15.0f && Values[2] == 20.0f && Values[3] == 30.0f;
}

bool Verify_InsertShiftsFollowing()
{
	if (!InsertShiftsFollowing()) return false;
	if (!InsertShiftsFollowingBool()) return false;
	if (!InsertShiftsFollowingFString()) return false;
	if (!InsertShiftsFollowingFVector()) return false;
	if (!InsertShiftsFollowingFloat()) return false;
	TArray<int32> Arr_InsertShiftsFollowing;
	FillByInsertShiftsFollowing(Arr_InsertShiftsFollowing);
	if (!ReadInsertShiftsFollowing(Arr_InsertShiftsFollowing)) return false;
	MutateInsertShiftsFollowing(Arr_InsertShiftsFollowing);
	TArray<bool> Arr_InsertShiftsFollowingBool;
	FillByInsertShiftsFollowingBool(Arr_InsertShiftsFollowingBool);
	if (!ReadInsertShiftsFollowingBool(Arr_InsertShiftsFollowingBool)) return false;
	MutateInsertShiftsFollowingBool(Arr_InsertShiftsFollowingBool);
	TArray<FString> Arr_InsertShiftsFollowingFString;
	FillByInsertShiftsFollowingFString(Arr_InsertShiftsFollowingFString);
	if (!ReadInsertShiftsFollowingFString(Arr_InsertShiftsFollowingFString)) return false;
	MutateInsertShiftsFollowingFString(Arr_InsertShiftsFollowingFString);
	TArray<FVector> Arr_InsertShiftsFollowingFVector;
	FillByInsertShiftsFollowingFVector(Arr_InsertShiftsFollowingFVector);
	if (!ReadInsertShiftsFollowingFVector(Arr_InsertShiftsFollowingFVector)) return false;
	MutateInsertShiftsFollowingFVector(Arr_InsertShiftsFollowingFVector);
	TArray<float> Arr_InsertShiftsFollowingFloat;
	FillByInsertShiftsFollowingFloat(Arr_InsertShiftsFollowingFloat);
	if (!ReadInsertShiftsFollowingFloat(Arr_InsertShiftsFollowingFloat)) return false;
	MutateInsertShiftsFollowingFloat(Arr_InsertShiftsFollowingFloat);
	return true;
}
/** @end */
