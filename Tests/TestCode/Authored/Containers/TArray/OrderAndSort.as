/**
 * @summary Pure value TArray Sort, Swap, and Shuffle tests.
 * @topic Containers, TArray, GameHost, Positive, JIT, OrderAndSort
 */

/**
 * @begin SortAscending
 * @summary Sort orders elements in ascending order.
 */
void FillBySortAscending(TArray<int32>& Result)
{
	Result.Add(30);
	Result.Add(10);
	Result.Add(20);
	Result.Sort();
}

void FillBySortAscendingBool(TArray<bool>& Result)
{
	Result.Add(true);
	Result.Add(false);
	Result.Add(true);
	Result.Sort();
}

void FillBySortAscendingFString(TArray<FString>& Result)
{
	Result.Add("c");
	Result.Add("a");
	Result.Add("b");
	Result.Sort();
}

void FillBySortAscendingFloat(TArray<float>& Result)
{
	Result.Add(30.0f);
	Result.Add(10.0f);
	Result.Add(20.0f);
	Result.Sort();
}

void MutateSortAscending(TArray<int32>& Values)
{
	Values.Sort();
}

void MutateSortAscendingBool(TArray<bool>& Values)
{
	Values.Sort();
}

void MutateSortAscendingFString(TArray<FString>& Values)
{
	Values.Sort();
}

void MutateSortAscendingFloat(TArray<float>& Values)
{
	Values.Sort();
}

bool ReadSortAscending(const TArray<int32>& Values)
{
	return Values.Num() == 3 && Values[0] == 10 && Values[1] == 20 && Values[2] == 30;
}

bool ReadSortAscendingBool(const TArray<bool>& Values)
{
	return Values.Num() == 3 && Values[0] == false && Values[1] == true && Values[2] == true;
}

bool ReadSortAscendingFString(const TArray<FString>& Values)
{
	return Values.Num() == 3 && Values[0] == "a" && Values[1] == "b" && Values[2] == "c";
}

bool ReadSortAscendingFloat(const TArray<float>& Values)
{
	return Values.Num() == 3 && Values[0] == 10.0f && Values[1] == 20.0f && Values[2] == 30.0f;
}

bool SortAscending()
{
	TArray<int32> Values;
	Values.Add(3);
	Values.Add(1);
	Values.Add(2);
	Values.Sort();
	bool bAscending = Values.Num() == 3 && Values[0] == 1 && Values[1] == 2 && Values[2] == 3;
	Values.Sort(true);
	bool bDescending = Values[0] == 3 && Values[1] == 2 && Values[2] == 1;
	Values.Sort(false);
	return bAscending && bDescending && Values[0] == 1 && Values[2] == 3;
}

bool SortAscendingBool()
{
	TArray<bool> Values;
	Values.Add(true);
	Values.Add(false);
	Values.Add(true);
	Values.Sort();
	bool bAscending = Values.Num() == 3 && Values[0] == false && Values[1] == true && Values[2] == true;
	Values.Sort(true);
	bool bDescending = Values[0] == true && Values[1] == true && Values[2] == false;
	Values.Sort(false);
	return bAscending && bDescending && Values[0] == false && Values[2] == true;
}

bool SortAscendingFString()
{
	TArray<FString> Values;
	Values.Add("c");
	Values.Add("a");
	Values.Add("b");
	Values.Sort();
	bool bAscending = Values.Num() == 3 && Values[0] == "a" && Values[1] == "b" && Values[2] == "c";
	Values.Sort(true);
	bool bDescending = Values[0] == "c" && Values[1] == "b" && Values[2] == "a";
	Values.Sort(false);
	return bAscending && bDescending && Values[0] == "a" && Values[2] == "c";
}

bool SortAscendingFloat()
{
	TArray<float> Values;
	Values.Add(3.0f);
	Values.Add(1.0f);
	Values.Add(2.0f);
	Values.Sort();
	bool bAscending = Values.Num() == 3 && Values[0] == 1.0f && Values[1] == 2.0f && Values[2] == 3.0f;
	Values.Sort(true);
	bool bDescending = Values[0] == 3.0f && Values[1] == 2.0f && Values[2] == 1.0f;
	Values.Sort(false);
	return bAscending && bDescending && Values[0] == 1.0f && Values[2] == 3.0f;
}

bool Verify_SortAscending()
{
	if (!SortAscending()) return false;
	if (!SortAscendingBool()) return false;
	if (!SortAscendingFString()) return false;
	if (!SortAscendingFloat()) return false;
	TArray<int32> Arr_SortAscending;
	FillBySortAscending(Arr_SortAscending);
	if (!ReadSortAscending(Arr_SortAscending)) return false;
	MutateSortAscending(Arr_SortAscending);
	TArray<bool> Arr_SortAscendingBool;
	FillBySortAscendingBool(Arr_SortAscendingBool);
	if (!ReadSortAscendingBool(Arr_SortAscendingBool)) return false;
	MutateSortAscendingBool(Arr_SortAscendingBool);
	TArray<FString> Arr_SortAscendingFString;
	FillBySortAscendingFString(Arr_SortAscendingFString);
	if (!ReadSortAscendingFString(Arr_SortAscendingFString)) return false;
	MutateSortAscendingFString(Arr_SortAscendingFString);
	TArray<float> Arr_SortAscendingFloat;
	FillBySortAscendingFloat(Arr_SortAscendingFloat);
	if (!ReadSortAscendingFloat(Arr_SortAscendingFloat)) return false;
	MutateSortAscendingFloat(Arr_SortAscendingFloat);
	return true;
}
/** @end */

/**
 * @begin SwapElements
 * @summary Swap exchanges two elements by index.
 */
void FillBySwapElements(TArray<int32>& Result)
{
	Result.Add(10);
	Result.Add(20);
	Result.Add(30);
	Result.Swap(0, 2);
}

void FillBySwapElementsBool(TArray<bool>& Result)
{
	Result.Add(false);
	Result.Add(true);
	Result.Add(true);
	Result.Swap(0, 2);
}

void FillBySwapElementsFString(TArray<FString>& Result)
{
	Result.Add("alpha");
	Result.Add("beta");
	Result.Add("gamma");
	Result.Swap(0, 2);
}

void FillBySwapElementsFVector(TArray<FVector>& Result)
{
	Result.Add(FVector(1.0f, 0.0f, 0.0f));
	Result.Add(FVector(0.0f, 1.0f, 0.0f));
	Result.Add(FVector(0.0f, 0.0f, 1.0f));
	Result.Swap(0, 2);
}

void FillBySwapElementsFloat(TArray<float>& Result)
{
	Result.Add(10.0f);
	Result.Add(20.0f);
	Result.Add(30.0f);
	Result.Swap(0, 2);
}

void MutateSwapElements(TArray<int32>& Values)
{
	Values.Swap(0, 2);
}

void MutateSwapElementsBool(TArray<bool>& Values)
{
	Values.Swap(0, 2);
}

void MutateSwapElementsFString(TArray<FString>& Values)
{
	Values.Swap(0, 2);
}

void MutateSwapElementsFVector(TArray<FVector>& Values)
{
	Values.Swap(0, 2);
}

void MutateSwapElementsFloat(TArray<float>& Values)
{
	Values.Swap(0, 2);
}

bool ReadSwapElements(const TArray<int32>& Values)
{
	return Values.Num() == 3 && Values[0] == 30 && Values[1] == 20 && Values[2] == 10;
}

bool ReadSwapElementsBool(const TArray<bool>& Values)
{
	return Values.Num() == 3 && Values[0] == true && Values[1] == true && Values[2] == false;
}

bool ReadSwapElementsFString(const TArray<FString>& Values)
{
	return Values.Num() == 3 && Values[0] == "gamma" && Values[1] == "beta" && Values[2] == "alpha";
}

bool ReadSwapElementsFVector(const TArray<FVector>& Values)
{
	return Values.Num() == 3
		&& Values[0].Equals(FVector(0.0f, 0.0f, 1.0f))
		&& Values[1].Equals(FVector(0.0f, 1.0f, 0.0f))
		&& Values[2].Equals(FVector(1.0f, 0.0f, 0.0f));
}

bool ReadSwapElementsFloat(const TArray<float>& Values)
{
	return Values.Num() == 3 && Values[0] == 30.0f && Values[1] == 20.0f && Values[2] == 10.0f;
}

bool SwapElements()
{
	TArray<int32> Values;
	Values.Add(10);
	Values.Add(20);
	Values.Add(30);
	Values.Swap(0, 2);
	Values.Swap(1, 1);
	return Values[0] == 30 && Values[2] == 10 && Values[1] == 20 && Values.Num() == 3;
}

bool SwapElementsBool()
{
	TArray<bool> Values;
	Values.Add(false);
	Values.Add(true);
	Values.Add(true);
	Values.Swap(0, 2);
	Values.Swap(1, 1);
	return Values[0] == true && Values[2] == false && Values[1] == true && Values.Num() == 3;
}

bool SwapElementsFString()
{
	TArray<FString> Values;
	Values.Add("alpha");
	Values.Add("beta");
	Values.Add("gamma");
	Values.Swap(0, 2);
	Values.Swap(1, 1);
	return Values[0] == "gamma" && Values[2] == "alpha" && Values[1] == "beta" && Values.Num() == 3;
}

bool SwapElementsFVector()
{
	TArray<FVector> Values;
	Values.Add(FVector(1.0f, 0.0f, 0.0f));
	Values.Add(FVector(0.0f, 1.0f, 0.0f));
	Values.Add(FVector(0.0f, 0.0f, 1.0f));
	Values.Swap(0, 2);
	Values.Swap(1, 1);
	return Values[0].Equals(FVector(0.0f, 0.0f, 1.0f))
		&& Values[2].Equals(FVector(1.0f, 0.0f, 0.0f))
		&& Values[1].Equals(FVector(0.0f, 1.0f, 0.0f))
		&& Values.Num() == 3;
}

bool SwapElementsFloat()
{
	TArray<float> Values;
	Values.Add(10.0f);
	Values.Add(20.0f);
	Values.Add(30.0f);
	Values.Swap(0, 2);
	Values.Swap(1, 1);
	return Values[0] == 30.0f && Values[2] == 10.0f && Values[1] == 20.0f && Values.Num() == 3;
}

bool Verify_SwapElements()
{
	if (!SwapElements()) return false;
	if (!SwapElementsBool()) return false;
	if (!SwapElementsFString()) return false;
	if (!SwapElementsFVector()) return false;
	if (!SwapElementsFloat()) return false;
	TArray<int32> Arr_SwapElements;
	FillBySwapElements(Arr_SwapElements);
	if (!ReadSwapElements(Arr_SwapElements)) return false;
	MutateSwapElements(Arr_SwapElements);
	TArray<bool> Arr_SwapElementsBool;
	FillBySwapElementsBool(Arr_SwapElementsBool);
	if (!ReadSwapElementsBool(Arr_SwapElementsBool)) return false;
	MutateSwapElementsBool(Arr_SwapElementsBool);
	TArray<FString> Arr_SwapElementsFString;
	FillBySwapElementsFString(Arr_SwapElementsFString);
	if (!ReadSwapElementsFString(Arr_SwapElementsFString)) return false;
	MutateSwapElementsFString(Arr_SwapElementsFString);
	TArray<FVector> Arr_SwapElementsFVector;
	FillBySwapElementsFVector(Arr_SwapElementsFVector);
	if (!ReadSwapElementsFVector(Arr_SwapElementsFVector)) return false;
	MutateSwapElementsFVector(Arr_SwapElementsFVector);
	TArray<float> Arr_SwapElementsFloat;
	FillBySwapElementsFloat(Arr_SwapElementsFloat);
	if (!ReadSwapElementsFloat(Arr_SwapElementsFloat)) return false;
	MutateSwapElementsFloat(Arr_SwapElementsFloat);
	return true;
}
/** @end */

/**
 * @begin ShufflePreservesMembership
 * @summary Shuffle permutes elements while preserving membership.
 */
void FillByShufflePreservesMembership(TArray<int32>& Result)
{
	Result.Add(10);
	Result.Add(20);
	Result.Add(30);
	Result.Shuffle();
}

void FillByShufflePreservesMembershipBool(TArray<bool>& Result)
{
	Result.Add(true);
	Result.Add(false);
	Result.Add(true);
	Result.Shuffle();
}

void FillByShufflePreservesMembershipFString(TArray<FString>& Result)
{
	Result.Add("alpha");
	Result.Add("beta");
	Result.Add("gamma");
	Result.Shuffle();
}

void FillByShufflePreservesMembershipFVector(TArray<FVector>& Result)
{
	Result.Add(FVector(1.0f, 0.0f, 0.0f));
	Result.Add(FVector(0.0f, 1.0f, 0.0f));
	Result.Add(FVector(0.0f, 0.0f, 1.0f));
	Result.Shuffle();
}

void FillByShufflePreservesMembershipFloat(TArray<float>& Result)
{
	Result.Add(10.0f);
	Result.Add(20.0f);
	Result.Add(30.0f);
	Result.Shuffle();
}

void MutateShufflePreservesMembership(TArray<int32>& Values)
{
	Values.Shuffle();
}

void MutateShufflePreservesMembershipBool(TArray<bool>& Values)
{
	Values.Shuffle();
}

void MutateShufflePreservesMembershipFString(TArray<FString>& Values)
{
	Values.Shuffle();
}

void MutateShufflePreservesMembershipFVector(TArray<FVector>& Values)
{
	Values.Shuffle();
}

void MutateShufflePreservesMembershipFloat(TArray<float>& Values)
{
	Values.Shuffle();
}

bool ReadShufflePreservesMembership(const TArray<int32>& Values)
{
	return Values.Num() == 3 && Values.Contains(10) && Values.Contains(20) && Values.Contains(30);
}

bool ReadShufflePreservesMembershipBool(const TArray<bool>& Values)
{
	return Values.Num() == 3 && Values.Contains(true) && Values.Contains(false);
}

bool ReadShufflePreservesMembershipFString(const TArray<FString>& Values)
{
	return Values.Num() == 3 && Values.Contains("alpha") && Values.Contains("beta") && Values.Contains("gamma");
}

bool ReadShufflePreservesMembershipFVector(const TArray<FVector>& Values)
{
	return Values.Num() == 3
		&& Values.Contains(FVector(1.0f, 0.0f, 0.0f))
		&& Values.Contains(FVector(0.0f, 1.0f, 0.0f))
		&& Values.Contains(FVector(0.0f, 0.0f, 1.0f));
}

bool ReadShufflePreservesMembershipFloat(const TArray<float>& Values)
{
	return Values.Num() == 3 && Values.Contains(10.0f) && Values.Contains(20.0f) && Values.Contains(30.0f);
}

bool ShufflePreservesMembership()
{
	TArray<int32> Values;
	Values.Add(1);
	Values.Add(2);
	Values.Add(3);
	Values.Shuffle();
	return Values.Num() == 3 && Values.Contains(1) && Values.Contains(2) && Values.Contains(3);
}

bool ShufflePreservesMembershipBool()
{
	TArray<bool> Values;
	Values.Add(true);
	Values.Add(false);
	Values.Add(true);
	Values.Shuffle();
	return Values.Num() == 3 && Values.Contains(true) && Values.Contains(false);
}

bool ShufflePreservesMembershipFString()
{
	TArray<FString> Values;
	Values.Add("alpha");
	Values.Add("beta");
	Values.Add("gamma");
	Values.Shuffle();
	return Values.Num() == 3 && Values.Contains("alpha") && Values.Contains("beta") && Values.Contains("gamma");
}

bool ShufflePreservesMembershipFVector()
{
	TArray<FVector> Values;
	Values.Add(FVector(1.0f, 0.0f, 0.0f));
	Values.Add(FVector(0.0f, 1.0f, 0.0f));
	Values.Add(FVector(0.0f, 0.0f, 1.0f));
	Values.Shuffle();
	return Values.Num() == 3
		&& Values.Contains(FVector(1.0f, 0.0f, 0.0f))
		&& Values.Contains(FVector(0.0f, 1.0f, 0.0f))
		&& Values.Contains(FVector(0.0f, 0.0f, 1.0f));
}

bool ShufflePreservesMembershipFloat()
{
	TArray<float> Values;
	Values.Add(1.0f);
	Values.Add(2.0f);
	Values.Add(3.0f);
	Values.Shuffle();
	return Values.Num() == 3 && Values.Contains(1.0f) && Values.Contains(2.0f) && Values.Contains(3.0f);
}

bool Verify_ShufflePreservesMembership()
{
	if (!ShufflePreservesMembership()) return false;
	if (!ShufflePreservesMembershipBool()) return false;
	if (!ShufflePreservesMembershipFString()) return false;
	if (!ShufflePreservesMembershipFVector()) return false;
	if (!ShufflePreservesMembershipFloat()) return false;
	TArray<int32> Arr_ShufflePreservesMembership;
	FillByShufflePreservesMembership(Arr_ShufflePreservesMembership);
	if (!ReadShufflePreservesMembership(Arr_ShufflePreservesMembership)) return false;
	MutateShufflePreservesMembership(Arr_ShufflePreservesMembership);
	TArray<bool> Arr_ShufflePreservesMembershipBool;
	FillByShufflePreservesMembershipBool(Arr_ShufflePreservesMembershipBool);
	if (!ReadShufflePreservesMembershipBool(Arr_ShufflePreservesMembershipBool)) return false;
	MutateShufflePreservesMembershipBool(Arr_ShufflePreservesMembershipBool);
	TArray<FString> Arr_ShufflePreservesMembershipFString;
	FillByShufflePreservesMembershipFString(Arr_ShufflePreservesMembershipFString);
	if (!ReadShufflePreservesMembershipFString(Arr_ShufflePreservesMembershipFString)) return false;
	MutateShufflePreservesMembershipFString(Arr_ShufflePreservesMembershipFString);
	TArray<FVector> Arr_ShufflePreservesMembershipFVector;
	FillByShufflePreservesMembershipFVector(Arr_ShufflePreservesMembershipFVector);
	if (!ReadShufflePreservesMembershipFVector(Arr_ShufflePreservesMembershipFVector)) return false;
	MutateShufflePreservesMembershipFVector(Arr_ShufflePreservesMembershipFVector);
	TArray<float> Arr_ShufflePreservesMembershipFloat;
	FillByShufflePreservesMembershipFloat(Arr_ShufflePreservesMembershipFloat);
	if (!ReadShufflePreservesMembershipFloat(Arr_ShufflePreservesMembershipFloat)) return false;
	MutateShufflePreservesMembershipFloat(Arr_ShufflePreservesMembershipFloat);
	return true;
}
/** @end */
