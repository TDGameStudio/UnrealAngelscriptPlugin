/**
 * @summary Pure value TArray Remove, Empty, and Reset tests.
 * @topic Containers, TArray, GameHost, Positive, JIT, Remove
 */

/**
 * @begin RemoveAllMatches
 * @summary Remove deletes all matching elements while preserving order.
 */
void FillByRemoveAllMatches(TArray<int32>& Result)
{
	Result.Add(1);
	Result.Add(2);
	Result.Add(3);
	Result.Add(2);
	Result.Add(4);
	Result.Add(2);
	Result.Add(5);
	Result.Remove(2);
}

void FillByRemoveAllMatchesBool(TArray<bool>& Result)
{
	Result.Add(true);
	Result.Add(false);
	Result.Add(true);
	Result.Add(false);
	Result.Add(true);
	Result.Remove(true);
}

void FillByRemoveAllMatchesFString(TArray<FString>& Result)
{
	Result.Add("alpha");
	Result.Add("beta");
	Result.Add("gamma");
	Result.Add("beta");
	Result.Add("delta");
	Result.Add("beta");
	Result.Add("echo");
	Result.Remove("beta");
}

void FillByRemoveAllMatchesFVector(TArray<FVector>& Result)
{
	Result.Add(FVector(1.0f, 0.0f, 0.0f));
	Result.Add(FVector(0.0f, 1.0f, 0.0f));
	Result.Add(FVector(0.0f, 0.0f, 1.0f));
	Result.Add(FVector(0.0f, 1.0f, 0.0f));
	Result.Add(FVector(1.0f, 1.0f, 0.0f));
	Result.Add(FVector(0.0f, 1.0f, 0.0f));
	Result.Add(FVector(0.0f, 1.0f, 1.0f));
	Result.Remove(FVector(0.0f, 1.0f, 0.0f));
}

void FillByRemoveAllMatchesFloat(TArray<float>& Result)
{
	Result.Add(1.0f);
	Result.Add(2.0f);
	Result.Add(3.0f);
	Result.Add(2.0f);
	Result.Add(4.0f);
	Result.Add(2.0f);
	Result.Add(5.0f);
	Result.Remove(2.0f);
}

void MutateRemoveAllMatches(TArray<int32>& Values)
{
	Values.Remove(2);
}

void MutateRemoveAllMatchesBool(TArray<bool>& Values)
{
	Values.Remove(true);
}

void MutateRemoveAllMatchesFString(TArray<FString>& Values)
{
	Values.Remove("beta");
}

void MutateRemoveAllMatchesFVector(TArray<FVector>& Values)
{
	Values.Remove(FVector(0.0f, 1.0f, 0.0f));
}

void MutateRemoveAllMatchesFloat(TArray<float>& Values)
{
	Values.Remove(2.0f);
}

bool ReadRemoveAllMatches(const TArray<int32>& Values)
{
	return Values.Num() == 4
		&& Values[0] == 1 && Values[1] == 3 && Values[2] == 4 && Values[3] == 5;
}

bool ReadRemoveAllMatchesBool(const TArray<bool>& Values)
{
	return Values.Num() == 2 && Values[0] == false && Values[1] == false;
}

bool ReadRemoveAllMatchesFString(const TArray<FString>& Values)
{
	return Values.Num() == 4
		&& Values[0] == "alpha" && Values[1] == "gamma" && Values[2] == "delta" && Values[3] == "echo";
}

bool ReadRemoveAllMatchesFVector(const TArray<FVector>& Values)
{
	return Values.Num() == 4
		&& Values[0].Equals(FVector(1.0f, 0.0f, 0.0f))
		&& Values[1].Equals(FVector(0.0f, 0.0f, 1.0f))
		&& Values[2].Equals(FVector(1.0f, 1.0f, 0.0f))
		&& Values[3].Equals(FVector(0.0f, 1.0f, 1.0f));
}

bool ReadRemoveAllMatchesFloat(const TArray<float>& Values)
{
	return Values.Num() == 4
		&& Values[0] == 1.0f && Values[1] == 3.0f && Values[2] == 4.0f && Values[3] == 5.0f;
}

bool RemoveAllMatches()
{
	TArray<int32> Values;
	Values.Add(1);
	Values.Add(2);
	Values.Add(1);
	int Removed = Values.Remove(1);
	int Missing = Values.Remove(9);
	return Removed == 2 && Missing == 0 && Values.Num() == 1 && Values[0] == 2;
}

bool RemoveAllMatchesBool()
{
	TArray<bool> Values;
	Values.Add(true);
	Values.Add(false);
	Values.Add(true);
	int Removed = Values.Remove(true);
	return Removed == 2 && Values.Num() == 1 && Values[0] == false;
}

bool RemoveAllMatchesFString()
{
	TArray<FString> Values;
	Values.Add("alpha");
	Values.Add("beta");
	Values.Add("alpha");
	int Removed = Values.Remove("alpha");
	int Missing = Values.Remove("zeta");
	return Removed == 2 && Missing == 0 && Values.Num() == 1 && Values[0] == "beta";
}

bool RemoveAllMatchesFVector()
{
	TArray<FVector> Values;
	Values.Add(FVector(1.0f, 0.0f, 0.0f));
	Values.Add(FVector(0.0f, 1.0f, 0.0f));
	Values.Add(FVector(1.0f, 0.0f, 0.0f));
	int Removed = Values.Remove(FVector(1.0f, 0.0f, 0.0f));
	int Missing = Values.Remove(FVector(0.0f, 0.0f, 1.0f));
	return Removed == 2 && Missing == 0 && Values.Num() == 1
		&& Values[0].Equals(FVector(0.0f, 1.0f, 0.0f));
}

bool RemoveAllMatchesFloat()
{
	TArray<float> Values;
	Values.Add(1.0f);
	Values.Add(2.0f);
	Values.Add(1.0f);
	int Removed = Values.Remove(1.0f);
	int Missing = Values.Remove(9.0f);
	return Removed == 2 && Missing == 0 && Values.Num() == 1 && Values[0] == 2.0f;
}

bool Verify_RemoveAllMatches()
{
	if (!RemoveAllMatches()) return false;
	if (!RemoveAllMatchesBool()) return false;
	if (!RemoveAllMatchesFString()) return false;
	if (!RemoveAllMatchesFVector()) return false;
	if (!RemoveAllMatchesFloat()) return false;
	TArray<int32> Arr_RemoveAllMatches;
	FillByRemoveAllMatches(Arr_RemoveAllMatches);
	if (!ReadRemoveAllMatches(Arr_RemoveAllMatches)) return false;
	MutateRemoveAllMatches(Arr_RemoveAllMatches);
	TArray<bool> Arr_RemoveAllMatchesBool;
	FillByRemoveAllMatchesBool(Arr_RemoveAllMatchesBool);
	if (!ReadRemoveAllMatchesBool(Arr_RemoveAllMatchesBool)) return false;
	MutateRemoveAllMatchesBool(Arr_RemoveAllMatchesBool);
	TArray<FString> Arr_RemoveAllMatchesFString;
	FillByRemoveAllMatchesFString(Arr_RemoveAllMatchesFString);
	if (!ReadRemoveAllMatchesFString(Arr_RemoveAllMatchesFString)) return false;
	MutateRemoveAllMatchesFString(Arr_RemoveAllMatchesFString);
	TArray<FVector> Arr_RemoveAllMatchesFVector;
	FillByRemoveAllMatchesFVector(Arr_RemoveAllMatchesFVector);
	if (!ReadRemoveAllMatchesFVector(Arr_RemoveAllMatchesFVector)) return false;
	MutateRemoveAllMatchesFVector(Arr_RemoveAllMatchesFVector);
	TArray<float> Arr_RemoveAllMatchesFloat;
	FillByRemoveAllMatchesFloat(Arr_RemoveAllMatchesFloat);
	if (!ReadRemoveAllMatchesFloat(Arr_RemoveAllMatchesFloat)) return false;
	MutateRemoveAllMatchesFloat(Arr_RemoveAllMatchesFloat);
	return true;
}
/** @end */

/**
 * @begin RemoveAtIndex
 * @summary RemoveAt deletes an element by index and shifts trailing elements.
 */
void FillByRemoveAtIndex(TArray<int32>& Result)
{
	Result.Add(1);
	Result.Add(2);
	Result.Add(3);
	Result.Add(4);
	Result.RemoveAt(0);
}

void FillByRemoveAtIndexBool(TArray<bool>& Result)
{
	Result.Add(true);
	Result.Add(false);
	Result.Add(true);
	Result.Add(false);
	Result.RemoveAt(0);
}

void FillByRemoveAtIndexFString(TArray<FString>& Result)
{
	Result.Add("alpha");
	Result.Add("beta");
	Result.Add("gamma");
	Result.Add("delta");
	Result.RemoveAt(0);
}

void FillByRemoveAtIndexFVector(TArray<FVector>& Result)
{
	Result.Add(FVector(1.0f, 0.0f, 0.0f));
	Result.Add(FVector(0.0f, 1.0f, 0.0f));
	Result.Add(FVector(0.0f, 0.0f, 1.0f));
	Result.Add(FVector(1.0f, 1.0f, 0.0f));
	Result.RemoveAt(0);
}

void FillByRemoveAtIndexFloat(TArray<float>& Result)
{
	Result.Add(1.0f);
	Result.Add(2.0f);
	Result.Add(3.0f);
	Result.Add(4.0f);
	Result.RemoveAt(0);
}

void MutateRemoveAtIndex(TArray<int32>& Values)
{
	Values.RemoveAt(0);
}

void MutateRemoveAtIndexBool(TArray<bool>& Values)
{
	Values.RemoveAt(0);
}

void MutateRemoveAtIndexFString(TArray<FString>& Values)
{
	Values.RemoveAt(0);
}

void MutateRemoveAtIndexFVector(TArray<FVector>& Values)
{
	Values.RemoveAt(0);
}

void MutateRemoveAtIndexFloat(TArray<float>& Values)
{
	Values.RemoveAt(0);
}

bool ReadRemoveAtIndex(const TArray<int32>& Values)
{
	return Values.Num() == 2 && Values[0] == 2 && Values[1] == 3;
}

bool ReadRemoveAtIndexBool(const TArray<bool>& Values)
{
	return Values.Num() == 2 && Values[0] == false && Values[1] == true;
}

bool ReadRemoveAtIndexFString(const TArray<FString>& Values)
{
	return Values.Num() == 2 && Values[0] == "beta" && Values[1] == "gamma";
}

bool ReadRemoveAtIndexFVector(const TArray<FVector>& Values)
{
	return Values.Num() == 2
		&& Values[0].Equals(FVector(0.0f, 1.0f, 0.0f))
		&& Values[1].Equals(FVector(0.0f, 0.0f, 1.0f));
}

bool ReadRemoveAtIndexFloat(const TArray<float>& Values)
{
	return Values.Num() == 2 && Values[0] == 2.0f && Values[1] == 3.0f;
}

bool RemoveAtIndex()
{
	TArray<int32> Values;
	Values.Add(1);
	Values.Add(2);
	Values.Add(3);
	Values.RemoveAt(1);
	return Values.Num() == 2 && Values[0] == 1 && Values[1] == 3;
}

bool RemoveAtIndexBool()
{
	TArray<bool> Values;
	Values.Add(true);
	Values.Add(false);
	Values.Add(true);
	Values.RemoveAt(1);
	return Values.Num() == 2 && Values[0] == true && Values[1] == true;
}

bool RemoveAtIndexFString()
{
	TArray<FString> Values;
	Values.Add("alpha");
	Values.Add("beta");
	Values.Add("gamma");
	Values.RemoveAt(1);
	return Values.Num() == 2 && Values[0] == "alpha" && Values[1] == "gamma";
}

bool RemoveAtIndexFVector()
{
	TArray<FVector> Values;
	Values.Add(FVector(1.0f, 0.0f, 0.0f));
	Values.Add(FVector(0.0f, 1.0f, 0.0f));
	Values.Add(FVector(0.0f, 0.0f, 1.0f));
	Values.RemoveAt(1);
	return Values.Num() == 2
		&& Values[0].Equals(FVector(1.0f, 0.0f, 0.0f))
		&& Values[1].Equals(FVector(0.0f, 0.0f, 1.0f));
}

bool RemoveAtIndexFloat()
{
	TArray<float> Values;
	Values.Add(1.0f);
	Values.Add(2.0f);
	Values.Add(3.0f);
	Values.RemoveAt(1);
	return Values.Num() == 2 && Values[0] == 1.0f && Values[1] == 3.0f;
}

bool Verify_RemoveAtIndex()
{
	if (!RemoveAtIndex()) return false;
	if (!RemoveAtIndexBool()) return false;
	if (!RemoveAtIndexFString()) return false;
	if (!RemoveAtIndexFVector()) return false;
	if (!RemoveAtIndexFloat()) return false;
	TArray<int32> Arr_RemoveAtIndex;
	FillByRemoveAtIndex(Arr_RemoveAtIndex);
	Arr_RemoveAtIndex.RemoveAt(2);
	if (!ReadRemoveAtIndex(Arr_RemoveAtIndex)) return false;
	MutateRemoveAtIndex(Arr_RemoveAtIndex);
	TArray<bool> Arr_RemoveAtIndexBool;
	FillByRemoveAtIndexBool(Arr_RemoveAtIndexBool);
	Arr_RemoveAtIndexBool.RemoveAt(2);
	if (!ReadRemoveAtIndexBool(Arr_RemoveAtIndexBool)) return false;
	MutateRemoveAtIndexBool(Arr_RemoveAtIndexBool);
	TArray<FString> Arr_RemoveAtIndexFString;
	FillByRemoveAtIndexFString(Arr_RemoveAtIndexFString);
	Arr_RemoveAtIndexFString.RemoveAt(2);
	if (!ReadRemoveAtIndexFString(Arr_RemoveAtIndexFString)) return false;
	MutateRemoveAtIndexFString(Arr_RemoveAtIndexFString);
	TArray<FVector> Arr_RemoveAtIndexFVector;
	FillByRemoveAtIndexFVector(Arr_RemoveAtIndexFVector);
	Arr_RemoveAtIndexFVector.RemoveAt(2);
	if (!ReadRemoveAtIndexFVector(Arr_RemoveAtIndexFVector)) return false;
	MutateRemoveAtIndexFVector(Arr_RemoveAtIndexFVector);
	TArray<float> Arr_RemoveAtIndexFloat;
	FillByRemoveAtIndexFloat(Arr_RemoveAtIndexFloat);
	Arr_RemoveAtIndexFloat.RemoveAt(2);
	if (!ReadRemoveAtIndexFloat(Arr_RemoveAtIndexFloat)) return false;
	MutateRemoveAtIndexFloat(Arr_RemoveAtIndexFloat);
	return true;
}
/** @end */

/**
 * @begin RemoveAtSwap
 * @summary RemoveAtSwap deletes an element by index without preserving order.
 */
void FillByRemoveAtSwap(TArray<int32>& Result)
{
	Result.Add(1);
	Result.Add(2);
	Result.Add(3);
	Result.Add(4);
	Result.RemoveAtSwap(0);
}

void FillByRemoveAtSwapBool(TArray<bool>& Result)
{
	Result.Add(true);
	Result.Add(false);
	Result.Add(false);
	Result.Add(false);
	Result.RemoveAtSwap(0);
}

void FillByRemoveAtSwapFString(TArray<FString>& Result)
{
	Result.Add("a");
	Result.Add("b");
	Result.Add("c");
	Result.Add("d");
	Result.RemoveAtSwap(0);
}

void FillByRemoveAtSwapFVector(TArray<FVector>& Result)
{
	Result.Add(FVector(1.0f, 0.0f, 0.0f));
	Result.Add(FVector(0.0f, 1.0f, 0.0f));
	Result.Add(FVector(0.0f, 0.0f, 1.0f));
	Result.Add(FVector(1.0f, 1.0f, 0.0f));
	Result.RemoveAtSwap(0);
}

void FillByRemoveAtSwapFloat(TArray<float>& Result)
{
	Result.Add(1.0f);
	Result.Add(2.0f);
	Result.Add(3.0f);
	Result.Add(4.0f);
	Result.RemoveAtSwap(0);
}

void MutateRemoveAtSwap(TArray<int32>& Values)
{
	Values.RemoveAtSwap(0);
}

void MutateRemoveAtSwapBool(TArray<bool>& Values)
{
	Values.RemoveAtSwap(0);
}

void MutateRemoveAtSwapFString(TArray<FString>& Values)
{
	Values.RemoveAtSwap(0);
}

void MutateRemoveAtSwapFVector(TArray<FVector>& Values)
{
	Values.RemoveAtSwap(0);
}

void MutateRemoveAtSwapFloat(TArray<float>& Values)
{
	Values.RemoveAtSwap(0);
}

bool ReadRemoveAtSwap(const TArray<int32>& Values)
{
	return Values.Num() == 3
		&& !Values.Contains(1)
		&& Values.Contains(2)
		&& Values.Contains(3)
		&& Values.Contains(4);
}

bool ReadRemoveAtSwapBool(const TArray<bool>& Values)
{
	return Values.Num() == 2 && !Values.Contains(true) && Values.Contains(false);
}

bool ReadRemoveAtSwapFString(const TArray<FString>& Values)
{
	return Values.Num() == 3
		&& !Values.Contains("a")
		&& Values.Contains("b")
		&& Values.Contains("c")
		&& Values.Contains("d");
}

bool ReadRemoveAtSwapFVector(const TArray<FVector>& Values)
{
	return Values.Num() == 3
		&& !Values[0].Equals(FVector(1.0f, 0.0f, 0.0f))
		&& !Values[1].Equals(FVector(1.0f, 0.0f, 0.0f))
		&& !Values[2].Equals(FVector(1.0f, 0.0f, 0.0f));
}

bool ReadRemoveAtSwapFloat(const TArray<float>& Values)
{
	return Values.Num() == 3
		&& !Values.Contains(1.0f)
		&& Values.Contains(2.0f)
		&& Values.Contains(3.0f)
		&& Values.Contains(4.0f);
}

bool RemoveAtSwap()
{
	TArray<int32> Values;
	Values.Add(1);
	Values.Add(2);
	Values.Add(3);
	Values.RemoveAtSwap(0);
	return Values.Num() == 2 && !Values.Contains(1);
}

bool RemoveAtSwapBool()
{
	TArray<bool> Values;
	Values.Add(true);
	Values.Add(false);
	Values.Add(false);
	Values.RemoveAtSwap(0);
	return Values.Num() == 2 && !Values.Contains(true);
}

bool RemoveAtSwapFString()
{
	TArray<FString> Values;
	Values.Add("alpha");
	Values.Add("beta");
	Values.Add("gamma");
	Values.RemoveAtSwap(0);
	return Values.Num() == 2 && !Values.Contains("alpha");
}

bool RemoveAtSwapFVector()
{
	TArray<FVector> Values;
	Values.Add(FVector(1.0f, 0.0f, 0.0f));
	Values.Add(FVector(0.0f, 1.0f, 0.0f));
	Values.Add(FVector(0.0f, 0.0f, 1.0f));
	Values.RemoveAtSwap(0);
	return Values.Num() == 2
		&& !Values[0].Equals(FVector(1.0f, 0.0f, 0.0f))
		&& !Values[1].Equals(FVector(1.0f, 0.0f, 0.0f));
}

bool RemoveAtSwapFloat()
{
	TArray<float> Values;
	Values.Add(1.0f);
	Values.Add(2.0f);
	Values.Add(3.0f);
	Values.RemoveAtSwap(0);
	return Values.Num() == 2 && !Values.Contains(1.0f);
}

bool Verify_RemoveAtSwap()
{
	if (!RemoveAtSwap()) return false;
	if (!RemoveAtSwapBool()) return false;
	if (!RemoveAtSwapFString()) return false;
	if (!RemoveAtSwapFVector()) return false;
	if (!RemoveAtSwapFloat()) return false;

	TArray<int32> Fill_Int;
	FillByRemoveAtSwap(Fill_Int);
	if (!ReadRemoveAtSwap(Fill_Int)) return false;
	TArray<int32> Mut_Int;
	Mut_Int.Add(1); Mut_Int.Add(2); Mut_Int.Add(3); Mut_Int.Add(4);
	MutateRemoveAtSwap(Mut_Int);
	if (!ReadRemoveAtSwap(Mut_Int)) return false;

	TArray<bool> Fill_Bool;
	FillByRemoveAtSwapBool(Fill_Bool);
	if (Fill_Bool.Num() != 3 || Fill_Bool.Contains(true)) return false;
	TArray<bool> Mut_Bool;
	Mut_Bool.Add(true); Mut_Bool.Add(false); Mut_Bool.Add(false);
	MutateRemoveAtSwapBool(Mut_Bool);
	if (!ReadRemoveAtSwapBool(Mut_Bool)) return false;

	TArray<FString> Fill_Str;
	FillByRemoveAtSwapFString(Fill_Str);
	if (!ReadRemoveAtSwapFString(Fill_Str)) return false;
	TArray<FString> Mut_Str;
	Mut_Str.Add("a"); Mut_Str.Add("b"); Mut_Str.Add("c"); Mut_Str.Add("d");
	MutateRemoveAtSwapFString(Mut_Str);
	if (!ReadRemoveAtSwapFString(Mut_Str)) return false;

	TArray<FVector> Fill_Vec;
	FillByRemoveAtSwapFVector(Fill_Vec);
	if (!ReadRemoveAtSwapFVector(Fill_Vec)) return false;
	TArray<FVector> Mut_Vec;
	Mut_Vec.Add(FVector(1.0f, 0.0f, 0.0f));
	Mut_Vec.Add(FVector(0.0f, 1.0f, 0.0f));
	Mut_Vec.Add(FVector(0.0f, 0.0f, 1.0f));
	Mut_Vec.Add(FVector(2.0f, 2.0f, 2.0f));
	MutateRemoveAtSwapFVector(Mut_Vec);
	if (!ReadRemoveAtSwapFVector(Mut_Vec)) return false;

	TArray<float> Fill_Flt;
	FillByRemoveAtSwapFloat(Fill_Flt);
	if (!ReadRemoveAtSwapFloat(Fill_Flt)) return false;
	TArray<float> Mut_Flt;
	Mut_Flt.Add(1.0f); Mut_Flt.Add(2.0f); Mut_Flt.Add(3.0f); Mut_Flt.Add(4.0f);
	MutateRemoveAtSwapFloat(Mut_Flt);
	if (!ReadRemoveAtSwapFloat(Mut_Flt)) return false;

	return true;
}
/** @end */

/**
 * @begin RemoveSinglePreservesOrder
 * @summary RemoveSingle deletes the first matching element while preserving order.
 */
void FillByRemoveSinglePreservesOrder(TArray<int32>& Result)
{
	Result.Add(1);
	Result.Add(2);
	Result.Add(2);
	Result.Add(3);
	Result.RemoveSingle(2);
}

void FillByRemoveSinglePreservesOrderBool(TArray<bool>& Result)
{
	Result.Add(true);
	Result.Add(false);
	Result.Add(false);
	Result.Add(true);
	Result.RemoveSingle(false);
}

void FillByRemoveSinglePreservesOrderFString(TArray<FString>& Result)
{
	Result.Add("a");
	Result.Add("b");
	Result.Add("b");
	Result.Add("c");
	Result.RemoveSingle("b");
}

void FillByRemoveSinglePreservesOrderFVector(TArray<FVector>& Result)
{
	Result.Add(FVector(1.0f, 0.0f, 0.0f));
	Result.Add(FVector(0.0f, 1.0f, 0.0f));
	Result.Add(FVector(0.0f, 1.0f, 0.0f));
	Result.Add(FVector(0.0f, 0.0f, 1.0f));
	Result.RemoveSingle(FVector(0.0f, 1.0f, 0.0f));
}

void FillByRemoveSinglePreservesOrderFloat(TArray<float>& Result)
{
	Result.Add(1.0f);
	Result.Add(2.0f);
	Result.Add(2.0f);
	Result.Add(3.0f);
	Result.RemoveSingle(2.0f);
}

void MutateRemoveSinglePreservesOrder(TArray<int32>& Values)
{
	Values.RemoveSingle(2);
}

void MutateRemoveSinglePreservesOrderBool(TArray<bool>& Values)
{
	Values.RemoveSingle(false);
}

void MutateRemoveSinglePreservesOrderFString(TArray<FString>& Values)
{
	Values.RemoveSingle("b");
}

void MutateRemoveSinglePreservesOrderFVector(TArray<FVector>& Values)
{
	Values.RemoveSingle(FVector(0.0f, 1.0f, 0.0f));
}

void MutateRemoveSinglePreservesOrderFloat(TArray<float>& Values)
{
	Values.RemoveSingle(2.0f);
}

bool ReadRemoveSinglePreservesOrder(const TArray<int32>& Values)
{
	return Values.Num() == 3 && Values[0] == 1 && Values[1] == 2 && Values[2] == 3;
}

bool ReadRemoveSinglePreservesOrderBool(const TArray<bool>& Values)
{
	return Values.Num() == 3 && Values[0] == true && Values[1] == false && Values[2] == true;
}

bool ReadRemoveSinglePreservesOrderFString(const TArray<FString>& Values)
{
	return Values.Num() == 3 && Values[0] == "a" && Values[1] == "b" && Values[2] == "c";
}

bool ReadRemoveSinglePreservesOrderFVector(const TArray<FVector>& Values)
{
	return Values.Num() == 3
		&& Values[0].Equals(FVector(1.0f, 0.0f, 0.0f))
		&& Values[1].Equals(FVector(0.0f, 1.0f, 0.0f))
		&& Values[2].Equals(FVector(0.0f, 0.0f, 1.0f));
}

bool ReadRemoveSinglePreservesOrderFloat(const TArray<float>& Values)
{
	return Values.Num() == 3 && Values[0] == 1.0f && Values[1] == 2.0f && Values[2] == 3.0f;
}

bool RemoveSinglePreservesOrder()
{
	TArray<int32> Values;
	Values.Add(1);
	Values.Add(2);
	Values.Add(1);
	int Removed = Values.RemoveSingle(1);
	int Missing = Values.RemoveSingle(9);
	return Removed == 1 && Missing == 0 && Values.Num() == 2 && Values[0] == 2 && Values[1] == 1;
}

bool RemoveSinglePreservesOrderBool()
{
	TArray<bool> Values;
	Values.Add(true);
	Values.Add(false);
	Values.Add(true);
	int Removed = Values.RemoveSingle(true);
	return Removed == 1 && Values.Num() == 2 && Values[0] == false && Values[1] == true;
}

bool RemoveSinglePreservesOrderFString()
{
	TArray<FString> Values;
	Values.Add("alpha");
	Values.Add("beta");
	Values.Add("alpha");
	int Removed = Values.RemoveSingle("alpha");
	int Missing = Values.RemoveSingle("zeta");
	return Removed == 1 && Missing == 0 && Values.Num() == 2 && Values[0] == "beta" && Values[1] == "alpha";
}

bool RemoveSinglePreservesOrderFVector()
{
	TArray<FVector> Values;
	Values.Add(FVector(1.0f, 0.0f, 0.0f));
	Values.Add(FVector(0.0f, 1.0f, 0.0f));
	Values.Add(FVector(1.0f, 0.0f, 0.0f));
	int Removed = Values.RemoveSingle(FVector(1.0f, 0.0f, 0.0f));
	int Missing = Values.RemoveSingle(FVector(0.0f, 0.0f, 1.0f));
	return Removed == 1 && Missing == 0 && Values.Num() == 2
		&& Values[0].Equals(FVector(0.0f, 1.0f, 0.0f))
		&& Values[1].Equals(FVector(1.0f, 0.0f, 0.0f));
}

bool RemoveSinglePreservesOrderFloat()
{
	TArray<float> Values;
	Values.Add(1.0f);
	Values.Add(2.0f);
	Values.Add(1.0f);
	int Removed = Values.RemoveSingle(1.0f);
	int Missing = Values.RemoveSingle(9.0f);
	return Removed == 1 && Missing == 0 && Values.Num() == 2 && Values[0] == 2.0f && Values[1] == 1.0f;
}

bool Verify_RemoveSinglePreservesOrder()
{
	if (!RemoveSinglePreservesOrder()) return false;
	if (!RemoveSinglePreservesOrderBool()) return false;
	if (!RemoveSinglePreservesOrderFString()) return false;
	if (!RemoveSinglePreservesOrderFVector()) return false;
	if (!RemoveSinglePreservesOrderFloat()) return false;
	TArray<int32> Arr_RemoveSinglePreservesOrder;
	FillByRemoveSinglePreservesOrder(Arr_RemoveSinglePreservesOrder);
	if (!ReadRemoveSinglePreservesOrder(Arr_RemoveSinglePreservesOrder)) return false;
	MutateRemoveSinglePreservesOrder(Arr_RemoveSinglePreservesOrder);
	TArray<bool> Arr_RemoveSinglePreservesOrderBool;
	FillByRemoveSinglePreservesOrderBool(Arr_RemoveSinglePreservesOrderBool);
	if (!ReadRemoveSinglePreservesOrderBool(Arr_RemoveSinglePreservesOrderBool)) return false;
	MutateRemoveSinglePreservesOrderBool(Arr_RemoveSinglePreservesOrderBool);
	TArray<FString> Arr_RemoveSinglePreservesOrderFString;
	FillByRemoveSinglePreservesOrderFString(Arr_RemoveSinglePreservesOrderFString);
	if (!ReadRemoveSinglePreservesOrderFString(Arr_RemoveSinglePreservesOrderFString)) return false;
	MutateRemoveSinglePreservesOrderFString(Arr_RemoveSinglePreservesOrderFString);
	TArray<FVector> Arr_RemoveSinglePreservesOrderFVector;
	FillByRemoveSinglePreservesOrderFVector(Arr_RemoveSinglePreservesOrderFVector);
	if (!ReadRemoveSinglePreservesOrderFVector(Arr_RemoveSinglePreservesOrderFVector)) return false;
	MutateRemoveSinglePreservesOrderFVector(Arr_RemoveSinglePreservesOrderFVector);
	TArray<float> Arr_RemoveSinglePreservesOrderFloat;
	FillByRemoveSinglePreservesOrderFloat(Arr_RemoveSinglePreservesOrderFloat);
	if (!ReadRemoveSinglePreservesOrderFloat(Arr_RemoveSinglePreservesOrderFloat)) return false;
	MutateRemoveSinglePreservesOrderFloat(Arr_RemoveSinglePreservesOrderFloat);
	return true;
}
/** @end */

/**
 * @begin RemoveSwap
 * @summary RemoveSwap and RemoveSingleSwap delete matching elements by swapping.
 */
void FillByRemoveSwap(TArray<int32>& Result)
{
	Result.Add(1);
	Result.Add(2);
	Result.Add(3);
	Result.Add(2);
	Result.Add(4);
	Result.RemoveSwap(2);
}

void FillByRemoveSwapBool(TArray<bool>& Result)
{
	Result.Add(true);
	Result.Add(false);
	Result.Add(true);
	Result.Add(false);
	Result.RemoveSwap(true);
}

void FillByRemoveSwapFString(TArray<FString>& Result)
{
	Result.Add("a");
	Result.Add("b");
	Result.Add("c");
	Result.Add("b");
	Result.RemoveSwap("b");
}

void FillByRemoveSwapFVector(TArray<FVector>& Result)
{
	Result.Add(FVector(1.0f, 0.0f, 0.0f));
	Result.Add(FVector(0.0f, 1.0f, 0.0f));
	Result.Add(FVector(0.0f, 0.0f, 1.0f));
	Result.Add(FVector(0.0f, 1.0f, 0.0f));
	Result.RemoveSwap(FVector(0.0f, 1.0f, 0.0f));
}

void FillByRemoveSwapFloat(TArray<float>& Result)
{
	Result.Add(1.0f);
	Result.Add(2.0f);
	Result.Add(3.0f);
	Result.Add(2.0f);
	Result.Add(4.0f);
	Result.RemoveSwap(2.0f);
}

void MutateRemoveSwap(TArray<int32>& Values)
{
	Values.RemoveSwap(2);
}

void MutateRemoveSwapBool(TArray<bool>& Values)
{
	Values.RemoveSwap(true);
}

void MutateRemoveSwapFString(TArray<FString>& Values)
{
	Values.RemoveSwap("b");
}

void MutateRemoveSwapFVector(TArray<FVector>& Values)
{
	Values.RemoveSwap(FVector(0.0f, 1.0f, 0.0f));
}

void MutateRemoveSwapFloat(TArray<float>& Values)
{
	Values.RemoveSwap(2.0f);
}

bool ReadRemoveSwap(const TArray<int32>& Values)
{
	return Values.Num() == 3
		&& !Values.Contains(2)
		&& Values.Contains(1)
		&& Values.Contains(3)
		&& Values.Contains(4);
}

bool ReadRemoveSwapBool(const TArray<bool>& Values)
{
	return Values.Num() == 2 && !Values.Contains(true) && Values.Contains(false);
}

bool ReadRemoveSwapFString(const TArray<FString>& Values)
{
	return Values.Num() == 2
		&& !Values.Contains("b")
		&& Values.Contains("a")
		&& Values.Contains("c");
}

bool ReadRemoveSwapFVector(const TArray<FVector>& Values)
{
	return Values.Num() == 2
		&& !Values[0].Equals(FVector(0.0f, 1.0f, 0.0f))
		&& !Values[1].Equals(FVector(0.0f, 1.0f, 0.0f));
}

bool ReadRemoveSwapFloat(const TArray<float>& Values)
{
	return Values.Num() == 3
		&& !Values.Contains(2.0f)
		&& Values.Contains(1.0f)
		&& Values.Contains(3.0f)
		&& Values.Contains(4.0f);
}

bool RemoveSingleSwap()
{
	TArray<int32> Values;
	Values.Add(1);
	Values.Add(2);
	Values.Add(1);
	int Removed = Values.RemoveSingleSwap(1);
	int Missing = Values.RemoveSingleSwap(9);
	return Removed == 1 && Missing == 0 && Values.Num() == 2;
}

bool RemoveSingleSwapReorders()
{
	TArray<int32> Values;
	Values.Add(10);
	Values.Add(20);
	Values.Add(30);
	int Removed = Values.RemoveSingleSwap(10);
	return Removed == 1 && Values.Num() == 2 && Values[0] == 30 && Values[1] == 20;
}

bool RemoveSwap()
{
	TArray<int32> Values;
	Values.Add(1);
	Values.Add(2);
	Values.Add(1);
	int Removed = Values.RemoveSwap(1);
	int Missing = Values.RemoveSwap(9);
	return Removed == 2 && Missing == 0 && Values.Num() == 1 && Values.Contains(2);
}

bool RemoveSwapBool()
{
	TArray<bool> Values;
	Values.Add(true);
	Values.Add(false);
	Values.Add(true);
	int Removed = Values.RemoveSwap(true);
	return Removed == 2 && Values.Num() == 1 && Values.Contains(false);
}

bool RemoveSwapFString()
{
	TArray<FString> Values;
	Values.Add("alpha");
	Values.Add("beta");
	Values.Add("alpha");
	int Removed = Values.RemoveSwap("alpha");
	int Missing = Values.RemoveSwap("zeta");
	return Removed == 2 && Missing == 0 && Values.Num() == 1 && Values.Contains("beta");
}

bool RemoveSwapFVector()
{
	TArray<FVector> Values;
	Values.Add(FVector(1.0f, 0.0f, 0.0f));
	Values.Add(FVector(0.0f, 1.0f, 0.0f));
	Values.Add(FVector(1.0f, 0.0f, 0.0f));
	int Removed = Values.RemoveSwap(FVector(1.0f, 0.0f, 0.0f));
	int Missing = Values.RemoveSwap(FVector(0.0f, 0.0f, 1.0f));
	return Removed == 2 && Missing == 0 && Values.Num() == 1
		&& Values[0].Equals(FVector(0.0f, 1.0f, 0.0f));
}

bool RemoveSwapFloat()
{
	TArray<float> Values;
	Values.Add(1.0f);
	Values.Add(2.0f);
	Values.Add(1.0f);
	int Removed = Values.RemoveSwap(1.0f);
	int Missing = Values.RemoveSwap(9.0f);
	return Removed == 2 && Missing == 0 && Values.Num() == 1 && Values.Contains(2.0f);
}

bool Verify_RemoveSwap()
{
	if (!RemoveSingleSwap()) return false;
	if (!RemoveSingleSwapReorders()) return false;
	if (!RemoveSwap()) return false;
	if (!RemoveSwapBool()) return false;
	if (!RemoveSwapFString()) return false;
	if (!RemoveSwapFVector()) return false;
	if (!RemoveSwapFloat()) return false;
	TArray<int32> Arr_RemoveSwap;
	FillByRemoveSwap(Arr_RemoveSwap);
	if (!ReadRemoveSwap(Arr_RemoveSwap)) return false;
	MutateRemoveSwap(Arr_RemoveSwap);
	TArray<bool> Arr_RemoveSwapBool;
	FillByRemoveSwapBool(Arr_RemoveSwapBool);
	if (!ReadRemoveSwapBool(Arr_RemoveSwapBool)) return false;
	MutateRemoveSwapBool(Arr_RemoveSwapBool);
	TArray<FString> Arr_RemoveSwapFString;
	FillByRemoveSwapFString(Arr_RemoveSwapFString);
	if (!ReadRemoveSwapFString(Arr_RemoveSwapFString)) return false;
	MutateRemoveSwapFString(Arr_RemoveSwapFString);
	TArray<FVector> Arr_RemoveSwapFVector;
	FillByRemoveSwapFVector(Arr_RemoveSwapFVector);
	if (!ReadRemoveSwapFVector(Arr_RemoveSwapFVector)) return false;
	MutateRemoveSwapFVector(Arr_RemoveSwapFVector);
	TArray<float> Arr_RemoveSwapFloat;
	FillByRemoveSwapFloat(Arr_RemoveSwapFloat);
	if (!ReadRemoveSwapFloat(Arr_RemoveSwapFloat)) return false;
	MutateRemoveSwapFloat(Arr_RemoveSwapFloat);
	return true;
}
/** @end */

/**
 * @begin EmptyClearsNum
 * @summary Empty clears all elements from the array.
 */
bool EmptyClearsNum()
{
	TArray<int32> Values;
	Values.Add(1);
	Values.Add(2);
	Values.Empty();
	bool bDefaultEmpty = Values.IsEmpty() && Values.Num() == 0;
	Values.Add(1);
	Values.Empty(8);
	return bDefaultEmpty && Values.IsEmpty() && Values.Max() >= 8;
}

bool EmptyClearsNumBool()
{
	TArray<bool> Values;
	Values.Add(false);
	Values.Add(true);
	Values.Empty();
	bool bDefaultEmpty = Values.IsEmpty() && Values.Num() == 0;
	Values.Add(false);
	Values.Empty(8);
	return bDefaultEmpty && Values.IsEmpty() && Values.Max() >= 8;
}

bool EmptyClearsNumFString()
{
	TArray<FString> Values;
	Values.Add("alpha");
	Values.Add("beta");
	Values.Empty();
	bool bDefaultEmpty = Values.IsEmpty() && Values.Num() == 0;
	Values.Add("alpha");
	Values.Empty(8);
	return bDefaultEmpty && Values.IsEmpty() && Values.Max() >= 8;
}

bool EmptyClearsNumFVector()
{
	TArray<FVector> Values;
	Values.Add(FVector(1.0f, 0.0f, 0.0f));
	Values.Add(FVector(0.0f, 1.0f, 0.0f));
	Values.Empty();
	bool bDefaultEmpty = Values.IsEmpty() && Values.Num() == 0;
	Values.Add(FVector(1.0f, 0.0f, 0.0f));
	Values.Empty(8);
	return bDefaultEmpty && Values.IsEmpty() && Values.Max() >= 8;
}

bool EmptyClearsNumFloat()
{
	TArray<float> Values;
	Values.Add(1.0f);
	Values.Add(2.0f);
	Values.Empty();
	bool bDefaultEmpty = Values.IsEmpty() && Values.Num() == 0;
	Values.Add(1.0f);
	Values.Empty(8);
	return bDefaultEmpty && Values.IsEmpty() && Values.Max() >= 8;
}

void FillByEmptyClearsNum(TArray<int32>& Result)
{
	Result.Add(10);
	Result.Add(20);
	Result.Add(30);
	Result.Empty();
}

void FillByEmptyClearsNumBool(TArray<bool>& Result)
{
	Result.Add(false);
	Result.Add(true);
	Result.Add(false);
	Result.Empty();
}

void FillByEmptyClearsNumFString(TArray<FString>& Result)
{
	Result.Add("alpha");
	Result.Add("beta");
	Result.Add("gamma");
	Result.Empty();
}

void FillByEmptyClearsNumFVector(TArray<FVector>& Result)
{
	Result.Add(FVector(1.0f, 0.0f, 0.0f));
	Result.Add(FVector(0.0f, 1.0f, 0.0f));
	Result.Add(FVector(0.0f, 0.0f, 1.0f));
	Result.Empty();
}

void FillByEmptyClearsNumFloat(TArray<float>& Result)
{
	Result.Add(10.0f);
	Result.Add(20.0f);
	Result.Add(30.0f);
	Result.Empty();
}

void MutateEmptyClearsNum(TArray<int32>& Values)
{
	Values.Empty();
}

void MutateEmptyClearsNumBool(TArray<bool>& Values)
{
	Values.Empty();
}

void MutateEmptyClearsNumFString(TArray<FString>& Values)
{
	Values.Empty();
}

void MutateEmptyClearsNumFVector(TArray<FVector>& Values)
{
	Values.Empty();
}

void MutateEmptyClearsNumFloat(TArray<float>& Values)
{
	Values.Empty();
}

bool ReadEmptyClearsNum(const TArray<int32>& Values)
{
	return Values.IsEmpty() && Values.Num() == 0;
}

bool ReadEmptyClearsNumBool(const TArray<bool>& Values)
{
	return Values.IsEmpty() && Values.Num() == 0;
}

bool ReadEmptyClearsNumFString(const TArray<FString>& Values)
{
	return Values.IsEmpty() && Values.Num() == 0;
}

bool ReadEmptyClearsNumFVector(const TArray<FVector>& Values)
{
	return Values.IsEmpty() && Values.Num() == 0;
}

bool ReadEmptyClearsNumFloat(const TArray<float>& Values)
{
	return Values.IsEmpty() && Values.Num() == 0;
}

bool Verify_EmptyClearsNum()
{
	if (!EmptyClearsNum()) return false;
	if (!EmptyClearsNumBool()) return false;
	if (!EmptyClearsNumFString()) return false;
	if (!EmptyClearsNumFVector()) return false;
	if (!EmptyClearsNumFloat()) return false;
	TArray<int32> Arr_EmptyClearsNum;
	FillByEmptyClearsNum(Arr_EmptyClearsNum);
	if (!ReadEmptyClearsNum(Arr_EmptyClearsNum)) return false;
	MutateEmptyClearsNum(Arr_EmptyClearsNum);
	TArray<bool> Arr_EmptyClearsNumBool;
	FillByEmptyClearsNumBool(Arr_EmptyClearsNumBool);
	if (!ReadEmptyClearsNumBool(Arr_EmptyClearsNumBool)) return false;
	MutateEmptyClearsNumBool(Arr_EmptyClearsNumBool);
	TArray<FString> Arr_EmptyClearsNumFString;
	FillByEmptyClearsNumFString(Arr_EmptyClearsNumFString);
	if (!ReadEmptyClearsNumFString(Arr_EmptyClearsNumFString)) return false;
	MutateEmptyClearsNumFString(Arr_EmptyClearsNumFString);
	TArray<FVector> Arr_EmptyClearsNumFVector;
	FillByEmptyClearsNumFVector(Arr_EmptyClearsNumFVector);
	if (!ReadEmptyClearsNumFVector(Arr_EmptyClearsNumFVector)) return false;
	MutateEmptyClearsNumFVector(Arr_EmptyClearsNumFVector);
	TArray<float> Arr_EmptyClearsNumFloat;
	FillByEmptyClearsNumFloat(Arr_EmptyClearsNumFloat);
	if (!ReadEmptyClearsNumFloat(Arr_EmptyClearsNumFloat)) return false;
	MutateEmptyClearsNumFloat(Arr_EmptyClearsNumFloat);
	return true;
}
/** @end */

/**
 * @begin ResetClearsNum
 * @summary Reset clears all elements while preserving allocation.
 */
void FillThenReset(TArray<int32>& Result)
{
	Result.Add(1);
	Result.Add(2);
	Result.Add(3);
	Result.Reset();
}

void FillThenResetBool(TArray<bool>& Result)
{
	Result.Add(true);
	Result.Add(false);
	Result.Add(true);
	Result.Reset();
}

void FillThenResetFString(TArray<FString>& Result)
{
	Result.Add("alpha");
	Result.Add("beta");
	Result.Add("gamma");
	Result.Reset();
}

void FillThenResetFVector(TArray<FVector>& Result)
{
	Result.Add(FVector(1.0f, 0.0f, 0.0f));
	Result.Add(FVector(0.0f, 1.0f, 0.0f));
	Result.Add(FVector(0.0f, 0.0f, 1.0f));
	Result.Reset();
}

void FillThenResetFloat(TArray<float>& Result)
{
	Result.Add(1.0f);
	Result.Add(2.0f);
	Result.Add(3.0f);
	Result.Reset();
}

void MutateResetClearsNum(TArray<int32>& Values)
{
	Values.Reset();
}

void MutateResetClearsNumBool(TArray<bool>& Values)
{
	Values.Reset();
}

void MutateResetClearsNumFString(TArray<FString>& Values)
{
	Values.Reset();
}

void MutateResetClearsNumFVector(TArray<FVector>& Values)
{
	Values.Reset();
}

void MutateResetClearsNumFloat(TArray<float>& Values)
{
	Values.Reset();
}

bool ReadResetClearsNum(const TArray<int32>& Values)
{
	return Values.Num() == 0 && Values.IsEmpty();
}

bool ReadResetClearsNumBool(const TArray<bool>& Values)
{
	return Values.Num() == 0 && Values.IsEmpty();
}

bool ReadResetClearsNumFString(const TArray<FString>& Values)
{
	return Values.Num() == 0 && Values.IsEmpty();
}

bool ReadResetClearsNumFVector(const TArray<FVector>& Values)
{
	return Values.Num() == 0 && Values.IsEmpty();
}

bool ReadResetClearsNumFloat(const TArray<float>& Values)
{
	return Values.Num() == 0 && Values.IsEmpty();
}

bool ResetClearsNum()
{
	TArray<int32> Values;
	Values.Add(1);
	Values.Add(2);
	Values.Reset();
	bool bDefaultReset = Values.IsEmpty();
	Values.Add(1);
	Values.Reset(4);
	return bDefaultReset && Values.IsEmpty() && Values.Max() >= 4;
}

bool ResetClearsNumBool()
{
	TArray<bool> Values;
	Values.Add(true);
	Values.Add(false);
	Values.Reset();
	bool bDefaultReset = Values.IsEmpty();
	Values.Add(true);
	Values.Reset(4);
	return bDefaultReset && Values.IsEmpty() && Values.Max() >= 4;
}

bool ResetClearsNumFString()
{
	TArray<FString> Values;
	Values.Add("alpha");
	Values.Add("beta");
	Values.Reset();
	bool bDefaultReset = Values.IsEmpty();
	Values.Add("alpha");
	Values.Reset(4);
	return bDefaultReset && Values.IsEmpty() && Values.Max() >= 4;
}

bool ResetClearsNumFVector()
{
	TArray<FVector> Values;
	Values.Add(FVector(1.0f, 0.0f, 0.0f));
	Values.Add(FVector(0.0f, 1.0f, 0.0f));
	Values.Reset();
	bool bDefaultReset = Values.IsEmpty();
	Values.Add(FVector(1.0f, 0.0f, 0.0f));
	Values.Reset(4);
	return bDefaultReset && Values.IsEmpty() && Values.Max() >= 4;
}

bool ResetClearsNumFloat()
{
	TArray<float> Values;
	Values.Add(1.0f);
	Values.Add(2.0f);
	Values.Reset();
	bool bDefaultReset = Values.IsEmpty();
	Values.Add(1.0f);
	Values.Reset(4);
	return bDefaultReset && Values.IsEmpty() && Values.Max() >= 4;
}

bool Verify_ResetClearsNum()
{
	if (!ResetClearsNum()) return false;
	if (!ResetClearsNumBool()) return false;
	if (!ResetClearsNumFString()) return false;
	if (!ResetClearsNumFVector()) return false;
	if (!ResetClearsNumFloat()) return false;
	TArray<int32> Arr_ResetClearsNum;
	FillThenReset(Arr_ResetClearsNum);
	if (!ReadResetClearsNum(Arr_ResetClearsNum)) return false;
	MutateResetClearsNum(Arr_ResetClearsNum);
	TArray<bool> Arr_ResetClearsNumBool;
	FillThenResetBool(Arr_ResetClearsNumBool);
	if (!ReadResetClearsNumBool(Arr_ResetClearsNumBool)) return false;
	MutateResetClearsNumBool(Arr_ResetClearsNumBool);
	TArray<FString> Arr_ResetClearsNumFString;
	FillThenResetFString(Arr_ResetClearsNumFString);
	if (!ReadResetClearsNumFString(Arr_ResetClearsNumFString)) return false;
	MutateResetClearsNumFString(Arr_ResetClearsNumFString);
	TArray<FVector> Arr_ResetClearsNumFVector;
	FillThenResetFVector(Arr_ResetClearsNumFVector);
	if (!ReadResetClearsNumFVector(Arr_ResetClearsNumFVector)) return false;
	MutateResetClearsNumFVector(Arr_ResetClearsNumFVector);
	TArray<float> Arr_ResetClearsNumFloat;
	FillThenResetFloat(Arr_ResetClearsNumFloat);
	if (!ReadResetClearsNumFloat(Arr_ResetClearsNumFloat)) return false;
	MutateResetClearsNumFloat(Arr_ResetClearsNumFloat);
	return true;
}
/** @end */
