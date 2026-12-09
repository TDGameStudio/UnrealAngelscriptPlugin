/**
 * @summary Pure value TArray construction, Reserve, Shrink, SetNum, Copy, and MoveAssign tests.
 * @topic Containers, TArray, GameHost, Positive, JIT, CapacityAndCopy
 */

/**
 * @begin EmptyConstruction
 * @summary Default-constructed TArrays start empty across pure value types.
 */
bool EmptyConstruction()
{
	TArray<int32> Numbers;
	TArray<FName> Names;
	return Numbers.IsEmpty() && Numbers.Num() == 0
		&& Names.IsEmpty() && Names.Num() == 0;
}

bool EmptyConstructionBool()
{
	TArray<bool> Values;
	return Values.IsEmpty() && Values.Num() == 0;
}

bool EmptyConstructionFString()
{
	TArray<FString> Values;
	return Values.IsEmpty() && Values.Num() == 0;
}

bool EmptyConstructionFVector()
{
	TArray<FVector> Values;
	return Values.IsEmpty() && Values.Num() == 0;
}

bool EmptyConstructionFloat()
{
	TArray<float> Values;
	return Values.IsEmpty() && Values.Num() == 0;
}

bool Verify_EmptyConstruction()
{
	if (!EmptyConstruction()) return false;
	if (!EmptyConstructionBool()) return false;
	if (!EmptyConstructionFString()) return false;
	if (!EmptyConstructionFVector()) return false;
	if (!EmptyConstructionFloat()) return false;
	return true;
}
/** @end */

/**
 * @begin ReserveAndCapacity
 * @summary Reserve, Shrink, SetNum, SetNumZeroed, Max, GetSlack, and GetAllocatedSize.
 */
bool CapacityResize()
{
	TArray<int32> Values;
	Values.Reserve(64);
	Values.Add(1);

	if (Values.Max() < 64)
	{
		return false;
	}

	Values.Shrink();
	return Values.Num() == 1 && Values.Max() < 64;
}

void FillByReserveGrowsMaxWithoutChangingNum(TArray<int32>& Result)
{
	Result.Reserve(32);
}

void FillByReserveGrowsMaxWithoutChangingNumBool(TArray<bool>& Result)
{
	Result.Reserve(32);
}

void FillByReserveGrowsMaxWithoutChangingNumFString(TArray<FString>& Result)
{
	Result.Reserve(32);
}

void FillByReserveGrowsMaxWithoutChangingNumFVector(TArray<FVector>& Result)
{
	Result.Reserve(32);
}

void FillByReserveGrowsMaxWithoutChangingNumFloat(TArray<float>& Result)
{
	Result.Reserve(32);
}

bool GetAllocatedSizeGrowsWithReserve()
{
	TArray<int32> Empty;
	TArray<int32> Values;
	Values.Add(1);
	Values.Reserve(8);
	int64 EmptyBytes = Empty.GetAllocatedSize();
	int64 PopulatedBytes = Values.GetAllocatedSize();
	return EmptyBytes >= 0 && PopulatedBytes >= EmptyBytes;
}

bool GetSlackEqualsMaxMinusNum()
{
	TArray<int32> Empty;
	TArray<int32> Values;
	Values.Add(1);
	Values.Reserve(8);
	int Slack = Values.GetSlack();
	return Empty.GetSlack() >= 0 && Slack == Values.Max() - Values.Num() && Slack >= 0;
}

bool MaxAllocatedCount()
{
	TArray<int32> Empty;
	TArray<int32> Values;
	Values.Add(1);
	Values.Reserve(8);
	int ReservedMax = Values.Max();
	return Empty.Max() >= 0 && ReservedMax >= 8 && ReservedMax >= Values.Num();
}

void MutateReserveGrowsMaxWithoutChangingNum(TArray<int32>& Values)
{
	Values.Reserve(100);
}

void MutateReserveGrowsMaxWithoutChangingNumBool(TArray<bool>& Values)
{
	Values.Reserve(100);
}

void MutateReserveGrowsMaxWithoutChangingNumFString(TArray<FString>& Values)
{
	Values.Reserve(100);
}

void MutateReserveGrowsMaxWithoutChangingNumFVector(TArray<FVector>& Values)
{
	Values.Reserve(100);
}

void MutateReserveGrowsMaxWithoutChangingNumFloat(TArray<float>& Values)
{
	Values.Reserve(100);
}

bool ReadReserveGrowsMaxWithoutChangingNum(const TArray<int32>& Values)
{
	return Values.Num() == 0 && Values.Max() >= 32 && Values.GetSlack() >= 32;
}

bool ReadReserveGrowsMaxWithoutChangingNumBool(const TArray<bool>& Values)
{
	return Values.Num() == 0 && Values.Max() >= 32 && Values.GetSlack() >= 32;
}

bool ReadReserveGrowsMaxWithoutChangingNumFString(const TArray<FString>& Values)
{
	return Values.Num() == 0 && Values.Max() >= 32 && Values.GetSlack() >= 32;
}

bool ReadReserveGrowsMaxWithoutChangingNumFVector(const TArray<FVector>& Values)
{
	return Values.Num() == 0 && Values.Max() >= 32 && Values.GetSlack() >= 32;
}

bool ReadReserveGrowsMaxWithoutChangingNumFloat(const TArray<float>& Values)
{
	return Values.Num() == 0 && Values.Max() >= 32 && Values.GetSlack() >= 32;
}

bool ReserveClampsBelowNum()
{
	TArray<int32> Values;
	Values.Add(10);
	Values.Add(20);
	Values.Reserve(1);
	return Values.Num() == 2 && Values.Max() >= 2 && Values[0] == 10 && Values[1] == 20;
}

bool ReserveGrowsMaxWithoutChangingNum()
{
	TArray<int32> Values;
	Values.Reserve(100);
	if (Values.Num() != 0 || Values.Max() < 100 || Values.GetSlack() < 100)
	{
		return false;
	}

	for (int Index = 0; Index < 10; ++Index)
	{
		Values.Add(Index * 10);
	}
	return Values.Num() == 10 && Values[0] == 0 && Values[9] == 90 && Values.Max() >= 100;
}

bool ReserveGrowsMaxWithoutChangingNumBool()
{
	TArray<bool> Values;
	Values.Reserve(100);
	if (Values.Num() != 0 || Values.Max() < 100 || Values.GetSlack() < 100)
	{
		return false;
	}

	for (int Index = 0; Index < 10; ++Index)
	{
		Values.Add(Index % 2 == 0);
	}
	return Values.Num() == 10 && Values[0] == true && Values[1] == false && Values.Max() >= 100;
}

bool ReserveGrowsMaxWithoutChangingNumFString()
{
	TArray<FString> Values;
	Values.Reserve(100);
	if (Values.Num() != 0 || Values.Max() < 100 || Values.GetSlack() < 100)
	{
		return false;
	}

	for (int Index = 0; Index < 10; ++Index)
	{
		Values.Add("alpha");
	}
	return Values.Num() == 10 && Values[0] == "alpha" && Values[9] == "alpha" && Values.Max() >= 100;
}

bool ReserveGrowsMaxWithoutChangingNumFVector()
{
	TArray<FVector> Values;
	Values.Reserve(100);
	if (Values.Num() != 0 || Values.Max() < 100 || Values.GetSlack() < 100)
	{
		return false;
	}

	for (int Index = 0; Index < 10; ++Index)
	{
		Values.Add(FVector(1.0f, 0.0f, 0.0f));
	}
	return Values.Num() == 10
		&& Values[0].Equals(FVector(1.0f, 0.0f, 0.0f))
		&& Values[9].Equals(FVector(1.0f, 0.0f, 0.0f))
		&& Values.Max() >= 100;
}

bool ReserveGrowsMaxWithoutChangingNumFloat()
{
	TArray<float> Values;
	Values.Reserve(100);
	if (Values.Num() != 0 || Values.Max() < 100 || Values.GetSlack() < 100)
	{
		return false;
	}

	for (int Index = 0; Index < 10; ++Index)
	{
		Values.Add(1.0f);
	}
	return Values.Num() == 10 && Values[0] == 1.0f && Values[9] == 1.0f && Values.Max() >= 100;
}

bool ReserveGrowsSlack()
{
	TArray<int32> Values;
	Values.Add(1);
	int CountBefore = Values.Num();
	Values.Reserve(8);
	Values.Reserve();
	return Values.Num() == CountBefore && Values.Max() >= 8 && Values[0] == 1;
}

bool SetNumGrowsAndShrinks()
{
	TArray<int32> Values;
	Values.Add(1);
	Values.SetNum(3);
	bool bGrew = Values.Num() == 3 && Values[0] == 1;
	Values.SetNum(1);
	bool bShrunk = Values.Num() == 1 && Values[0] == 1;
	Values.SetNum();
	return bGrew && bShrunk && Values.Num() == 0;
}

bool SetNumZeroedAppendsZeros()
{
	TArray<int32> Values;
	Values.Add(1);
	Values.SetNumZeroed(3);
	bool bGrewZeroed = Values.Num() == 3 && Values[0] == 1 && Values[1] == 0 && Values[2] == 0;
	Values.SetNumZeroed();
	return bGrewZeroed && Values.Num() == 0;
}

bool SetNumZeroedPrimitive()
{
	TArray<int32> Values;
	Values.SetNumZeroed(2);
	return Values.Num() == 2 && Values[0] == 0 && Values[1] == 0;
}

bool ShrinkReleasesSlack()
{
	TArray<int32> Values;
	Values.Add(1);
	Values.Reserve(16);
	int SlackBefore = Values.GetSlack();
	Values.Shrink();
	int SlackAfter = Values.GetSlack();
	bool bPopulatedShrink = Values.Num() == 1 && Values[0] == 1 && SlackAfter <= SlackBefore;
	Values.Empty(16);
	Values.Shrink();
	return bPopulatedShrink && Values.IsEmpty();
}

bool Verify_ReserveAndCapacity()
{
	if (!CapacityResize()) return false;
	if (!GetAllocatedSizeGrowsWithReserve()) return false;
	if (!GetSlackEqualsMaxMinusNum()) return false;
	if (!MaxAllocatedCount()) return false;
	if (!ReserveClampsBelowNum()) return false;
	if (!ReserveGrowsMaxWithoutChangingNum()) return false;
	if (!ReserveGrowsMaxWithoutChangingNumBool()) return false;
	if (!ReserveGrowsMaxWithoutChangingNumFString()) return false;
	if (!ReserveGrowsMaxWithoutChangingNumFVector()) return false;
	if (!ReserveGrowsMaxWithoutChangingNumFloat()) return false;
	if (!ReserveGrowsSlack()) return false;
	if (!SetNumGrowsAndShrinks()) return false;
	if (!SetNumZeroedAppendsZeros()) return false;
	if (!SetNumZeroedPrimitive()) return false;
	if (!ShrinkReleasesSlack()) return false;
	TArray<int32> Arr_ReserveGrowsMaxWithoutChangingNum;
	FillByReserveGrowsMaxWithoutChangingNum(Arr_ReserveGrowsMaxWithoutChangingNum);
	if (!ReadReserveGrowsMaxWithoutChangingNum(Arr_ReserveGrowsMaxWithoutChangingNum)) return false;
	MutateReserveGrowsMaxWithoutChangingNum(Arr_ReserveGrowsMaxWithoutChangingNum);
	TArray<bool> Arr_ReserveGrowsMaxWithoutChangingNumBool;
	FillByReserveGrowsMaxWithoutChangingNumBool(Arr_ReserveGrowsMaxWithoutChangingNumBool);
	if (!ReadReserveGrowsMaxWithoutChangingNumBool(Arr_ReserveGrowsMaxWithoutChangingNumBool)) return false;
	MutateReserveGrowsMaxWithoutChangingNumBool(Arr_ReserveGrowsMaxWithoutChangingNumBool);
	TArray<FString> Arr_ReserveGrowsMaxWithoutChangingNumFString;
	FillByReserveGrowsMaxWithoutChangingNumFString(Arr_ReserveGrowsMaxWithoutChangingNumFString);
	if (!ReadReserveGrowsMaxWithoutChangingNumFString(Arr_ReserveGrowsMaxWithoutChangingNumFString)) return false;
	MutateReserveGrowsMaxWithoutChangingNumFString(Arr_ReserveGrowsMaxWithoutChangingNumFString);
	TArray<FVector> Arr_ReserveGrowsMaxWithoutChangingNumFVector;
	FillByReserveGrowsMaxWithoutChangingNumFVector(Arr_ReserveGrowsMaxWithoutChangingNumFVector);
	if (!ReadReserveGrowsMaxWithoutChangingNumFVector(Arr_ReserveGrowsMaxWithoutChangingNumFVector)) return false;
	MutateReserveGrowsMaxWithoutChangingNumFVector(Arr_ReserveGrowsMaxWithoutChangingNumFVector);
	TArray<float> Arr_ReserveGrowsMaxWithoutChangingNumFloat;
	FillByReserveGrowsMaxWithoutChangingNumFloat(Arr_ReserveGrowsMaxWithoutChangingNumFloat);
	if (!ReadReserveGrowsMaxWithoutChangingNumFloat(Arr_ReserveGrowsMaxWithoutChangingNumFloat)) return false;
	MutateReserveGrowsMaxWithoutChangingNumFloat(Arr_ReserveGrowsMaxWithoutChangingNumFloat);
	return true;
}
/** @end */

/**
 * @begin CopyAssign
 * @summary Copy assignment duplicates elements independently.
 */
bool CopyAssign()
{
	TArray<int32> Right;
	Right.Add(1);
	Right.Add(2);
	TArray<int32> Left;
	Left = Right;
	bool bCopiedEqual = Left == Right && Left.Num() == 2 && Left[0] == 1;
	Right.Add(3);
	bool bCopyIndependent = Left.Num() == 2 && Right.Num() == 3;
	TArray<FString> StringRight;
	StringRight.Add("Alpha");
	TArray<FString> StringLeft;
	StringLeft = StringRight;
	return bCopiedEqual && bCopyIndependent && StringLeft.Num() == 1 && StringLeft[0] == "Alpha";
}

bool CopyAssignBool()
{
	TArray<bool> Right;
	Right.Add(false);
	Right.Add(true);
	TArray<bool> Left;
	Left = Right;
	bool bCopiedEqual = Left == Right && Left.Num() == 2 && Left[0] == false && Left[1] == true;
	Right.Add(false);
	bool bCopyIndependent = Left.Num() == 2 && Right.Num() == 3;
	return bCopiedEqual && bCopyIndependent;
}

bool CopyAssignFString()
{
	TArray<FString> Right;
	Right.Add("alpha");
	Right.Add("beta");
	TArray<FString> Left;
	Left = Right;
	bool bCopiedEqual = Left == Right && Left.Num() == 2 && Left[0] == "alpha" && Left[1] == "beta";
	Right.Add("gamma");
	bool bCopyIndependent = Left.Num() == 2 && Right.Num() == 3;
	return bCopiedEqual && bCopyIndependent;
}

bool CopyAssignFVector()
{
	TArray<FVector> Right;
	Right.Add(FVector(1.0f, 0.0f, 0.0f));
	Right.Add(FVector(0.0f, 1.0f, 0.0f));
	TArray<FVector> Left;
	Left = Right;
	bool bCopiedEqual = Left.Num() == 2
		&& Left[0].Equals(FVector(1.0f, 0.0f, 0.0f))
		&& Left[1].Equals(FVector(0.0f, 1.0f, 0.0f));
	Right.Add(FVector(0.0f, 0.0f, 1.0f));
	bool bCopyIndependent = Left.Num() == 2 && Right.Num() == 3;
	return bCopiedEqual && bCopyIndependent;
}

bool CopyAssignFloat()
{
	TArray<float> Right;
	Right.Add(1.0f);
	Right.Add(2.0f);
	TArray<float> Left;
	Left = Right;
	bool bCopiedEqual = Left == Right && Left.Num() == 2 && Left[0] == 1.0f && Left[1] == 2.0f;
	Right.Add(3.0f);
	bool bCopyIndependent = Left.Num() == 2 && Right.Num() == 3;
	return bCopiedEqual && bCopyIndependent;
}

void FillByCopyAssign(TArray<int32>& Result)
{
	TArray<int32> Source;
	Source.Add(1);
	Source.Add(2);
	Result = Source;
}

void FillByCopyAssignBool(TArray<bool>& Result)
{
	TArray<bool> Source;
	Source.Add(false);
	Source.Add(true);
	Result = Source;
}

void FillByCopyAssignFString(TArray<FString>& Result)
{
	TArray<FString> Source;
	Source.Add("alpha");
	Source.Add("beta");
	Result = Source;
}

void FillByCopyAssignFVector(TArray<FVector>& Result)
{
	TArray<FVector> Source;
	Source.Add(FVector(1.0f, 0.0f, 0.0f));
	Source.Add(FVector(0.0f, 1.0f, 0.0f));
	Result = Source;
}

void FillByCopyAssignFloat(TArray<float>& Result)
{
	TArray<float> Source;
	Source.Add(1.0f);
	Source.Add(2.0f);
	Result = Source;
}

void MutateCopyAssign(TArray<int32>& Values)
{
	TArray<int32> Source;
	Source.Add(1);
	Source.Add(2);
	Values = Source;
}

void MutateCopyAssignBool(TArray<bool>& Values)
{
	TArray<bool> Source;
	Source.Add(false);
	Source.Add(true);
	Values = Source;
}

void MutateCopyAssignFString(TArray<FString>& Values)
{
	TArray<FString> Source;
	Source.Add("alpha");
	Source.Add("beta");
	Values = Source;
}

void MutateCopyAssignFVector(TArray<FVector>& Values)
{
	TArray<FVector> Source;
	Source.Add(FVector(1.0f, 0.0f, 0.0f));
	Source.Add(FVector(0.0f, 1.0f, 0.0f));
	Values = Source;
}

void MutateCopyAssignFloat(TArray<float>& Values)
{
	TArray<float> Source;
	Source.Add(1.0f);
	Source.Add(2.0f);
	Values = Source;
}

bool ReadCopyAssign(const TArray<int32>& Values)
{
	return Values.Num() == 2 && Values[0] == 1 && Values[1] == 2;
}

bool ReadCopyAssignBool(const TArray<bool>& Values)
{
	return Values.Num() == 2 && Values[0] == false && Values[1] == true;
}

bool ReadCopyAssignFString(const TArray<FString>& Values)
{
	return Values.Num() == 2 && Values[0] == "alpha" && Values[1] == "beta";
}

bool ReadCopyAssignFVector(const TArray<FVector>& Values)
{
	return Values.Num() == 2
		&& Values[0].Equals(FVector(1.0f, 0.0f, 0.0f))
		&& Values[1].Equals(FVector(0.0f, 1.0f, 0.0f));
}

bool ReadCopyAssignFloat(const TArray<float>& Values)
{
	return Values.Num() == 2 && Values[0] == 1.0f && Values[1] == 2.0f;
}

bool Verify_CopyAssign()
{
	if (!CopyAssign()) return false;
	if (!CopyAssignBool()) return false;
	if (!CopyAssignFString()) return false;
	if (!CopyAssignFVector()) return false;
	if (!CopyAssignFloat()) return false;
	TArray<int32> Arr_CopyAssign;
	FillByCopyAssign(Arr_CopyAssign);
	if (!ReadCopyAssign(Arr_CopyAssign)) return false;
	MutateCopyAssign(Arr_CopyAssign);
	TArray<bool> Arr_CopyAssignBool;
	FillByCopyAssignBool(Arr_CopyAssignBool);
	if (!ReadCopyAssignBool(Arr_CopyAssignBool)) return false;
	MutateCopyAssignBool(Arr_CopyAssignBool);
	TArray<FString> Arr_CopyAssignFString;
	FillByCopyAssignFString(Arr_CopyAssignFString);
	if (!ReadCopyAssignFString(Arr_CopyAssignFString)) return false;
	MutateCopyAssignFString(Arr_CopyAssignFString);
	TArray<FVector> Arr_CopyAssignFVector;
	FillByCopyAssignFVector(Arr_CopyAssignFVector);
	if (!ReadCopyAssignFVector(Arr_CopyAssignFVector)) return false;
	MutateCopyAssignFVector(Arr_CopyAssignFVector);
	TArray<float> Arr_CopyAssignFloat;
	FillByCopyAssignFloat(Arr_CopyAssignFloat);
	if (!ReadCopyAssignFloat(Arr_CopyAssignFloat)) return false;
	MutateCopyAssignFloat(Arr_CopyAssignFloat);
	return true;
}
/** @end */

/**
 * @begin CopyRangeAndSlice
 * @summary Copy duplicates subranges and slices between arrays.
 */
bool CopyRange()
{
	TArray<int32> Source;
	Source.Add(10);
	Source.Add(20);
	Source.Add(30);
	Source.Add(40);
	TArray<int32> Dest;
	Dest.SetNum(3);
	Dest.Copy(Source, 1, 2);
	TArray<int32> DestIndexed;
	DestIndexed.SetNum(4);
	DestIndexed.Copy(Source, 0, 2, 1);
	return Dest.Num() >= 2 && Dest[0] == 20 && Dest[1] == 30 && DestIndexed[1] == 10 && DestIndexed[2] == 20;
}

bool CopyRangeBool()
{
	TArray<bool> Source;
	Source.Add(false);
	Source.Add(true);
	Source.Add(false);
	Source.Add(true);
	TArray<bool> Dest;
	Dest.SetNum(3);
	Dest.Copy(Source, 1, 2);
	TArray<bool> DestIndexed;
	DestIndexed.SetNum(4);
	DestIndexed.Copy(Source, 0, 2, 1);
	return Dest.Num() >= 2 && Dest[0] == true && Dest[1] == false && DestIndexed[1] == false && DestIndexed[2] == true;
}

bool CopyRangeFString()
{
	TArray<FString> Source;
	Source.Add("alpha");
	Source.Add("beta");
	Source.Add("gamma");
	Source.Add("delta");
	TArray<FString> Dest;
	Dest.SetNum(3);
	Dest.Copy(Source, 1, 2);
	TArray<FString> DestIndexed;
	DestIndexed.SetNum(4);
	DestIndexed.Copy(Source, 0, 2, 1);
	return Dest.Num() >= 2 && Dest[0] == "beta" && Dest[1] == "gamma" && DestIndexed[1] == "alpha" && DestIndexed[2] == "beta";
}

bool CopyRangeFVector()
{
	TArray<FVector> Source;
	Source.Add(FVector(1.0f, 0.0f, 0.0f));
	Source.Add(FVector(0.0f, 1.0f, 0.0f));
	Source.Add(FVector(0.0f, 0.0f, 1.0f));
	Source.Add(FVector(1.0f, 1.0f, 0.0f));
	TArray<FVector> Dest;
	Dest.SetNum(3);
	Dest.Copy(Source, 1, 2);
	TArray<FVector> DestIndexed;
	DestIndexed.SetNum(4);
	DestIndexed.Copy(Source, 0, 2, 1);
	return Dest.Num() >= 2
		&& Dest[0].Equals(FVector(0.0f, 1.0f, 0.0f))
		&& Dest[1].Equals(FVector(0.0f, 0.0f, 1.0f))
		&& DestIndexed[1].Equals(FVector(1.0f, 0.0f, 0.0f))
		&& DestIndexed[2].Equals(FVector(0.0f, 1.0f, 0.0f));
}

bool CopyRangeFloat()
{
	TArray<float> Source;
	Source.Add(10.0f);
	Source.Add(20.0f);
	Source.Add(30.0f);
	Source.Add(40.0f);
	TArray<float> Dest;
	Dest.SetNum(3);
	Dest.Copy(Source, 1, 2);
	TArray<float> DestIndexed;
	DestIndexed.SetNum(4);
	DestIndexed.Copy(Source, 0, 2, 1);
	return Dest.Num() >= 2 && Dest[0] == 20.0f && Dest[1] == 30.0f && DestIndexed[1] == 10.0f && DestIndexed[2] == 20.0f;
}

bool CopySlice()
{
	TArray<int32> Dest;
	Dest.Add(0);
	TArray<int32> Source;
	Source.Add(10);
	Dest.Copy(Source, 0, 1, 0);
	return Dest.Num() == 1 && Dest[0] == 10;
}

void FillByCopyRange(TArray<int32>& Result)
{
	Result.Add(0);
	Result.Add(0);
	Result.Add(0);
	Result.Add(0);
	TArray<int32> Source;
	Source.Add(7);
	Source.Add(8);
	Source.Add(9);
	Result.Copy(Source, 0, 3, 1);
}

void FillByCopyRangeBool(TArray<bool>& Result)
{
	Result.Add(false);
	Result.Add(false);
	Result.Add(false);
	TArray<bool> Source;
	Source.Add(true);
	Source.Add(false);
	Result.Copy(Source, 0, 2, 1);
}

void FillByCopyRangeFString(TArray<FString>& Result)
{
	Result.Add("-");
	Result.Add("-");
	Result.Add("-");
	TArray<FString> Source;
	Source.Add("x");
	Source.Add("y");
	Result.Copy(Source, 0, 2, 1);
}

void FillByCopyRangeFVector(TArray<FVector>& Result)
{
	Result.Add(FVector(0.0f, 0.0f, 0.0f));
	Result.Add(FVector(0.0f, 0.0f, 0.0f));
	Result.Add(FVector(0.0f, 0.0f, 0.0f));
	TArray<FVector> Source;
	Source.Add(FVector(1.0f, 0.0f, 0.0f));
	Source.Add(FVector(0.0f, 1.0f, 0.0f));
	Result.Copy(Source, 0, 2, 1);
}

void FillByCopyRangeFloat(TArray<float>& Result)
{
	Result.Add(0.0f);
	Result.Add(0.0f);
	Result.Add(0.0f);
	Result.Add(0.0f);
	TArray<float> Source;
	Source.Add(7.0f);
	Source.Add(8.0f);
	Source.Add(9.0f);
	Result.Copy(Source, 0, 3, 1);
}

void MutateCopyRange(TArray<int32>& Values)
{
	TArray<int32> Source;
	Source.Add(4);
	Source.Add(5);
	Values.Copy(Source, 0, 2, 0);
}

void MutateCopyRangeBool(TArray<bool>& Values)
{
	TArray<bool> Source;
	Source.Add(true);
	Source.Add(false);
	Values.Copy(Source, 0, 2, 0);
}

void MutateCopyRangeFString(TArray<FString>& Values)
{
	TArray<FString> Source;
	Source.Add("p");
	Source.Add("q");
	Values.Copy(Source, 0, 2, 0);
}

void MutateCopyRangeFVector(TArray<FVector>& Values)
{
	TArray<FVector> Source;
	Source.Add(FVector(1.0f, 0.0f, 0.0f));
	Source.Add(FVector(0.0f, 1.0f, 0.0f));
	Values.Copy(Source, 0, 2, 0);
}

void MutateCopyRangeFloat(TArray<float>& Values)
{
	TArray<float> Source;
	Source.Add(4.0f);
	Source.Add(5.0f);
	Values.Copy(Source, 0, 2, 0);
}

bool ReadCopyRange(const TArray<int32>& Values)
{
	return Values.Num() == 4 && Values[0] == 0 && Values[1] == 7 && Values[2] == 8 && Values[3] == 9;
}

bool ReadCopyRangeBool(const TArray<bool>& Values)
{
	return Values.Num() == 3 && Values[0] == false && Values[1] == true && Values[2] == false;
}

bool ReadCopyRangeFString(const TArray<FString>& Values)
{
	return Values.Num() == 3 && Values[0] == "-" && Values[1] == "x" && Values[2] == "y";
}

bool ReadCopyRangeFVector(const TArray<FVector>& Values)
{
	return Values.Num() == 3
		&& Values[0].Equals(FVector(0.0f, 0.0f, 0.0f))
		&& Values[1].Equals(FVector(1.0f, 0.0f, 0.0f))
		&& Values[2].Equals(FVector(0.0f, 1.0f, 0.0f));
}

bool ReadCopyRangeFloat(const TArray<float>& Values)
{
	return Values.Num() == 4 && Values[0] == 0.0f && Values[1] == 7.0f && Values[2] == 8.0f && Values[3] == 9.0f;
}

bool Verify_CopyRangeAndSlice()
{
	if (!CopyRange()) return false;
	if (!CopyRangeBool()) return false;
	if (!CopyRangeFString()) return false;
	if (!CopyRangeFVector()) return false;
	if (!CopyRangeFloat()) return false;
	if (!CopySlice()) return false;
	TArray<int32> Arr_CopyRange;
	FillByCopyRange(Arr_CopyRange);
	if (!ReadCopyRange(Arr_CopyRange)) return false;
	MutateCopyRange(Arr_CopyRange);
	TArray<bool> Arr_CopyRangeBool;
	FillByCopyRangeBool(Arr_CopyRangeBool);
	if (!ReadCopyRangeBool(Arr_CopyRangeBool)) return false;
	MutateCopyRangeBool(Arr_CopyRangeBool);
	TArray<FString> Arr_CopyRangeFString;
	FillByCopyRangeFString(Arr_CopyRangeFString);
	if (!ReadCopyRangeFString(Arr_CopyRangeFString)) return false;
	MutateCopyRangeFString(Arr_CopyRangeFString);
	TArray<FVector> Arr_CopyRangeFVector;
	FillByCopyRangeFVector(Arr_CopyRangeFVector);
	if (!ReadCopyRangeFVector(Arr_CopyRangeFVector)) return false;
	MutateCopyRangeFVector(Arr_CopyRangeFVector);
	TArray<float> Arr_CopyRangeFloat;
	FillByCopyRangeFloat(Arr_CopyRangeFloat);
	if (!ReadCopyRangeFloat(Arr_CopyRangeFloat)) return false;
	MutateCopyRangeFloat(Arr_CopyRangeFloat);
	return true;
}
/** @end */

/**
 * @begin MoveAssignAndReturn
 * @summary MoveAssignFrom transfers storage and ReturnIntArray returns by value.
 */
void FillByMoveAssignFrom(TArray<int32>& Result)
{
	TArray<int32> Source;
	Source.Add(1);
	Source.Add(2);
	Source.Add(3);
	Result.MoveAssignFrom(Source);
}

void FillByMoveAssignFromBool(TArray<bool>& Result)
{
	TArray<bool> Source;
	Source.Add(false);
	Source.Add(true);
	Source.Add(false);
	Result.MoveAssignFrom(Source);
}

void FillByMoveAssignFromFString(TArray<FString>& Result)
{
	TArray<FString> Source;
	Source.Add("alpha");
	Source.Add("beta");
	Result.MoveAssignFrom(Source);
}

void FillByMoveAssignFromFVector(TArray<FVector>& Result)
{
	TArray<FVector> Source;
	Source.Add(FVector(1.0f, 0.0f, 0.0f));
	Source.Add(FVector(0.0f, 1.0f, 0.0f));
	Result.MoveAssignFrom(Source);
}

void FillByMoveAssignFromFloat(TArray<float>& Result)
{
	TArray<float> Source;
	Source.Add(1.0f);
	Source.Add(2.0f);
	Source.Add(3.0f);
	Result.MoveAssignFrom(Source);
}

bool MoveAssignFrom()
{
	TArray<int32> Source;
	Source.Add(10);
	Source.Add(20);
	TArray<int32> Destination;
	Destination.Add(1);
	Destination.MoveAssignFrom(Source);
	return Destination.Num() == 2 && Destination[0] == 10 && Destination[1] == 20 && Source.IsEmpty() && Source.Num() == 0;
}

bool MoveAssignFromBool()
{
	TArray<bool> Source;
	Source.Add(true);
	Source.Add(false);
	TArray<bool> Destination;
	Destination.Add(false);
	Destination.MoveAssignFrom(Source);
	return Destination.Num() == 2 && Destination[0] == true && Destination[1] == false && Source.IsEmpty() && Source.Num() == 0;
}

bool MoveAssignFromFString()
{
	TArray<FString> Source;
	Source.Add("alpha");
	Source.Add("beta");
	TArray<FString> Destination;
	Destination.Add("keep");
	Destination.MoveAssignFrom(Source);
	return Destination.Num() == 2 && Destination[0] == "alpha" && Destination[1] == "beta" && Source.IsEmpty() && Source.Num() == 0;
}

bool MoveAssignFromFVector()
{
	TArray<FVector> Source;
	Source.Add(FVector(1.0f, 0.0f, 0.0f));
	Source.Add(FVector(0.0f, 1.0f, 0.0f));
	TArray<FVector> Destination;
	Destination.Add(FVector(1.0f, 1.0f, 1.0f));
	Destination.MoveAssignFrom(Source);
	return Destination.Num() == 2
		&& Destination[0].Equals(FVector(1.0f, 0.0f, 0.0f))
		&& Destination[1].Equals(FVector(0.0f, 1.0f, 0.0f))
		&& Source.IsEmpty()
		&& Source.Num() == 0;
}

bool MoveAssignFromFloat()
{
	TArray<float> Source;
	Source.Add(10.0f);
	Source.Add(20.0f);
	TArray<float> Destination;
	Destination.Add(1.0f);
	Destination.MoveAssignFrom(Source);
	return Destination.Num() == 2 && Destination[0] == 10.0f && Destination[1] == 20.0f && Source.IsEmpty() && Source.Num() == 0;
}

void MutateMoveAssignFrom(TArray<int32>& Values)
{
	TArray<int32> Source;
	Source.Add(1);
	Source.Add(2);
	Values.MoveAssignFrom(Source);
}

void MutateMoveAssignFromBool(TArray<bool>& Values)
{
	TArray<bool> Source;
	Source.Add(false);
	Source.Add(true);
	Values.MoveAssignFrom(Source);
}

void MutateMoveAssignFromFString(TArray<FString>& Values)
{
	TArray<FString> Source;
	Source.Add("alpha");
	Source.Add("beta");
	Values.MoveAssignFrom(Source);
}

void MutateMoveAssignFromFVector(TArray<FVector>& Values)
{
	TArray<FVector> Source;
	Source.Add(FVector(1.0f, 0.0f, 0.0f));
	Source.Add(FVector(0.0f, 1.0f, 0.0f));
	Values.MoveAssignFrom(Source);
}

void MutateMoveAssignFromFloat(TArray<float>& Values)
{
	TArray<float> Source;
	Source.Add(1.0f);
	Source.Add(2.0f);
	Values.MoveAssignFrom(Source);
}

bool ReadMoveAssignFrom(const TArray<int32>& Values)
{
	return Values.Num() == 3 && Values[0] == 1 && Values[1] == 2 && Values[2] == 3;
}

bool ReadMoveAssignFromBool(const TArray<bool>& Values)
{
	return Values.Num() == 3 && Values[0] == false && Values[1] == true && Values[2] == false;
}

bool ReadMoveAssignFromFString(const TArray<FString>& Values)
{
	return Values.Num() == 2 && Values[0] == "alpha" && Values[1] == "beta";
}

bool ReadMoveAssignFromFVector(const TArray<FVector>& Values)
{
	return Values.Num() == 2
		&& Values[0].Equals(FVector(1.0f, 0.0f, 0.0f))
		&& Values[1].Equals(FVector(0.0f, 1.0f, 0.0f));
}

bool ReadMoveAssignFromFloat(const TArray<float>& Values)
{
	return Values.Num() == 3 && Values[0] == 1.0f && Values[1] == 2.0f && Values[2] == 3.0f;
}

TArray<int32> ReturnIntArray()
{
	TArray<int32> Result;
	Result.Add(1);
	Result.Add(2);
	Result.Add(3);
	Result.Add(4);
	Result.Add(5);
	return Result;
}

bool Verify_MoveAssignAndReturn()
{
	if (!MoveAssignFrom()) return false;
	if (!MoveAssignFromBool()) return false;
	if (!MoveAssignFromFString()) return false;
	if (!MoveAssignFromFVector()) return false;
	if (!MoveAssignFromFloat()) return false;
	TArray<int32> ReturnedInts = ReturnIntArray();
	if (ReturnedInts.Num() != 5) return false;
	TArray<int32> Arr_MoveAssignFrom;
	FillByMoveAssignFrom(Arr_MoveAssignFrom);
	if (!ReadMoveAssignFrom(Arr_MoveAssignFrom)) return false;
	MutateMoveAssignFrom(Arr_MoveAssignFrom);
	TArray<bool> Arr_MoveAssignFromBool;
	FillByMoveAssignFromBool(Arr_MoveAssignFromBool);
	if (!ReadMoveAssignFromBool(Arr_MoveAssignFromBool)) return false;
	MutateMoveAssignFromBool(Arr_MoveAssignFromBool);
	TArray<FString> Arr_MoveAssignFromFString;
	FillByMoveAssignFromFString(Arr_MoveAssignFromFString);
	if (!ReadMoveAssignFromFString(Arr_MoveAssignFromFString)) return false;
	MutateMoveAssignFromFString(Arr_MoveAssignFromFString);
	TArray<FVector> Arr_MoveAssignFromFVector;
	FillByMoveAssignFromFVector(Arr_MoveAssignFromFVector);
	if (!ReadMoveAssignFromFVector(Arr_MoveAssignFromFVector)) return false;
	MutateMoveAssignFromFVector(Arr_MoveAssignFromFVector);
	TArray<float> Arr_MoveAssignFromFloat;
	FillByMoveAssignFromFloat(Arr_MoveAssignFromFloat);
	if (!ReadMoveAssignFromFloat(Arr_MoveAssignFromFloat)) return false;
	MutateMoveAssignFromFloat(Arr_MoveAssignFromFloat);
	return true;
}
/** @end */
