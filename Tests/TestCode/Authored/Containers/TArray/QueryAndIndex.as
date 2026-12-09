/**
 * @summary Pure value TArray Contains, FindIndex, indexing, Last, Num, and predicate tests.
 * @topic Containers, TArray, GameHost, Positive, JIT, QueryAndIndex
 */

/**
 * @begin ContainsReportsMembership
 * @summary Contains reports whether an element exists in the array.
 */
bool ContainsReportsMembership()
{
	TArray<int32> Empty;
	TArray<int32> Values;
	Values.Add(1);
	Values.Add(2);
	Values.Add(1);
	TArray<FString> Texts;
	Texts.Add("Alpha");
	return !Empty.Contains(1) && Values.Contains(2) && !Values.Contains(9) && Texts.Contains("Alpha");
}

bool ContainsReportsMembershipBool()
{
	TArray<bool> Empty;
	TArray<bool> Values;
	Values.Add(false);
	Values.Add(true);
	Values.Add(false);
	return !Empty.Contains(true) && Values.Contains(false) && Values.Contains(true);
}

bool ContainsReportsMembershipFString()
{
	TArray<FString> Empty;
	TArray<FString> Values;
	Values.Add("alpha");
	Values.Add("beta");
	Values.Add("gamma");
	return !Empty.Contains("alpha") && Values.Contains("beta") && !Values.Contains("omega");
}

bool ContainsReportsMembershipFVector()
{
	TArray<FVector> Empty;
	TArray<FVector> Values;
	Values.Add(FVector(1.0f, 0.0f, 0.0f));
	Values.Add(FVector(0.0f, 1.0f, 0.0f));
	Values.Add(FVector(0.0f, 0.0f, 1.0f));
	return !Empty.Contains(FVector(1.0f, 0.0f, 0.0f))
		&& Values.Contains(FVector(0.0f, 1.0f, 0.0f))
		&& !Values.Contains(FVector(1.0f, 1.0f, 1.0f));
}

bool ContainsReportsMembershipFloat()
{
	TArray<float> Empty;
	TArray<float> Values;
	Values.Add(10.0f);
	Values.Add(20.0f);
	Values.Add(30.0f);
	return !Empty.Contains(10.0f) && Values.Contains(20.0f) && !Values.Contains(99.0f);
}

void FillByContainsReportsMembership(TArray<int32>& Result)
{
	Result.Add(10);
	Result.Add(20);
	Result.Add(30);
}

void FillByContainsReportsMembershipBool(TArray<bool>& Result)
{
	Result.Add(false);
	Result.Add(true);
	Result.Add(false);
}

void FillByContainsReportsMembershipFString(TArray<FString>& Result)
{
	Result.Add("alpha");
	Result.Add("beta");
	Result.Add("gamma");
}

void FillByContainsReportsMembershipFVector(TArray<FVector>& Result)
{
	Result.Add(FVector(1.0f, 0.0f, 0.0f));
	Result.Add(FVector(0.0f, 1.0f, 0.0f));
	Result.Add(FVector(0.0f, 0.0f, 1.0f));
}

void FillByContainsReportsMembershipFloat(TArray<float>& Result)
{
	Result.Add(10.0f);
	Result.Add(20.0f);
	Result.Add(30.0f);
}

void MutateContainsReportsMembership(TArray<int32>& Values)
{
	Values.Add(30);
}

void MutateContainsReportsMembershipBool(TArray<bool>& Values)
{
	Values.Add(false);
}

void MutateContainsReportsMembershipFString(TArray<FString>& Values)
{
	Values.Add("gamma");
}

void MutateContainsReportsMembershipFVector(TArray<FVector>& Values)
{
	Values.Add(FVector(0.0f, 0.0f, 1.0f));
}

void MutateContainsReportsMembershipFloat(TArray<float>& Values)
{
	Values.Add(30.0f);
}

bool ReadContainsReportsMembership(const TArray<int32>& Values)
{
	return Values.Contains(10) && Values.Contains(20) && Values.Contains(30) && !Values.Contains(99);
}

bool ReadContainsReportsMembershipBool(const TArray<bool>& Values)
{
	return Values.Contains(false) && Values.Contains(true);
}

bool ReadContainsReportsMembershipFString(const TArray<FString>& Values)
{
	return Values.Contains("alpha") && Values.Contains("beta") && Values.Contains("gamma") && !Values.Contains("omega");
}

bool ReadContainsReportsMembershipFVector(const TArray<FVector>& Values)
{
	return Values.Contains(FVector(1.0f, 0.0f, 0.0f))
		&& Values.Contains(FVector(0.0f, 1.0f, 0.0f))
		&& Values.Contains(FVector(0.0f, 0.0f, 1.0f))
		&& !Values.Contains(FVector(1.0f, 1.0f, 1.0f));
}

bool ReadContainsReportsMembershipFloat(const TArray<float>& Values)
{
	return Values.Contains(10.0f) && Values.Contains(20.0f) && Values.Contains(30.0f) && !Values.Contains(99.0f);
}

bool Verify_ContainsReportsMembership()
{
	if (!ContainsReportsMembership()) return false;
	if (!ContainsReportsMembershipBool()) return false;
	if (!ContainsReportsMembershipFString()) return false;
	if (!ContainsReportsMembershipFVector()) return false;
	if (!ContainsReportsMembershipFloat()) return false;
	TArray<int32> Arr_ContainsReportsMembership;
	FillByContainsReportsMembership(Arr_ContainsReportsMembership);
	if (!ReadContainsReportsMembership(Arr_ContainsReportsMembership)) return false;
	MutateContainsReportsMembership(Arr_ContainsReportsMembership);
	TArray<bool> Arr_ContainsReportsMembershipBool;
	FillByContainsReportsMembershipBool(Arr_ContainsReportsMembershipBool);
	if (!ReadContainsReportsMembershipBool(Arr_ContainsReportsMembershipBool)) return false;
	MutateContainsReportsMembershipBool(Arr_ContainsReportsMembershipBool);
	TArray<FString> Arr_ContainsReportsMembershipFString;
	FillByContainsReportsMembershipFString(Arr_ContainsReportsMembershipFString);
	if (!ReadContainsReportsMembershipFString(Arr_ContainsReportsMembershipFString)) return false;
	MutateContainsReportsMembershipFString(Arr_ContainsReportsMembershipFString);
	TArray<FVector> Arr_ContainsReportsMembershipFVector;
	FillByContainsReportsMembershipFVector(Arr_ContainsReportsMembershipFVector);
	if (!ReadContainsReportsMembershipFVector(Arr_ContainsReportsMembershipFVector)) return false;
	MutateContainsReportsMembershipFVector(Arr_ContainsReportsMembershipFVector);
	TArray<float> Arr_ContainsReportsMembershipFloat;
	FillByContainsReportsMembershipFloat(Arr_ContainsReportsMembershipFloat);
	if (!ReadContainsReportsMembershipFloat(Arr_ContainsReportsMembershipFloat)) return false;
	MutateContainsReportsMembershipFloat(Arr_ContainsReportsMembershipFloat);
	return true;
}
/** @end */

/**
 * @begin FindIndexReturnsFirstOrMinusOne
 * @summary FindIndex returns the first matching index or -1.
 */
void FillByFindIndexReturnsFirstOrMinusOne(TArray<int32>& Result)
{
	Result.Add(10);
	Result.Add(20);
	Result.Add(10);
}

void FillByFindIndexReturnsFirstOrMinusOneBool(TArray<bool>& Result)
{
	Result.Add(false);
	Result.Add(true);
	Result.Add(false);
}

void FillByFindIndexReturnsFirstOrMinusOneFString(TArray<FString>& Result)
{
	Result.Add("alpha");
	Result.Add("beta");
	Result.Add("alpha");
}

void FillByFindIndexReturnsFirstOrMinusOneFVector(TArray<FVector>& Result)
{
	Result.Add(FVector(1.0f, 0.0f, 0.0f));
	Result.Add(FVector(0.0f, 1.0f, 0.0f));
	Result.Add(FVector(1.0f, 0.0f, 0.0f));
}

void FillByFindIndexReturnsFirstOrMinusOneFloat(TArray<float>& Result)
{
	Result.Add(10.0f);
	Result.Add(20.0f);
	Result.Add(10.0f);
}

bool FindIndexReturnsFirstOrMinusOne()
{
	TArray<int32> Empty;
	TArray<int32> Values;
	Values.Add(10);
	Values.Add(20);
	Values.Add(10);
	return Empty.FindIndex(10) == -1 && Values.FindIndex(10) == 0 && Values.FindIndex(20) == 1 && Values.FindIndex(99) == -1;
}

bool FindIndexReturnsFirstOrMinusOneBool()
{
	TArray<bool> Empty;
	TArray<bool> Values;
	Values.Add(false);
	Values.Add(true);
	Values.Add(false);
	return Empty.FindIndex(true) == -1 && Values.FindIndex(false) == 0 && Values.FindIndex(true) == 1;
}

bool FindIndexReturnsFirstOrMinusOneFString()
{
	TArray<FString> Empty;
	TArray<FString> Values;
	Values.Add("alpha");
	Values.Add("beta");
	Values.Add("alpha");
	return Empty.FindIndex("alpha") == -1
		&& Values.FindIndex("alpha") == 0
		&& Values.FindIndex("beta") == 1
		&& Values.FindIndex("omega") == -1;
}

bool FindIndexReturnsFirstOrMinusOneFVector()
{
	TArray<FVector> Empty;
	TArray<FVector> Values;
	Values.Add(FVector(1.0f, 0.0f, 0.0f));
	Values.Add(FVector(0.0f, 1.0f, 0.0f));
	Values.Add(FVector(1.0f, 0.0f, 0.0f));
	return Empty.FindIndex(FVector(1.0f, 0.0f, 0.0f)) == -1
		&& Values.FindIndex(FVector(1.0f, 0.0f, 0.0f)) == 0
		&& Values.FindIndex(FVector(0.0f, 1.0f, 0.0f)) == 1
		&& Values.FindIndex(FVector(1.0f, 1.0f, 1.0f)) == -1;
}

bool FindIndexReturnsFirstOrMinusOneFloat()
{
	TArray<float> Empty;
	TArray<float> Values;
	Values.Add(10.0f);
	Values.Add(20.0f);
	Values.Add(10.0f);
	return Empty.FindIndex(10.0f) == -1
		&& Values.FindIndex(10.0f) == 0
		&& Values.FindIndex(20.0f) == 1
		&& Values.FindIndex(99.0f) == -1;
}

void MutateFindIndexReturnsFirstOrMinusOne(TArray<int32>& Values)
{
	Values.Add(10);
}

void MutateFindIndexReturnsFirstOrMinusOneBool(TArray<bool>& Values)
{
	Values.Add(false);
}

void MutateFindIndexReturnsFirstOrMinusOneFString(TArray<FString>& Values)
{
	Values.Add("alpha");
}

void MutateFindIndexReturnsFirstOrMinusOneFVector(TArray<FVector>& Values)
{
	Values.Add(FVector(1.0f, 0.0f, 0.0f));
}

void MutateFindIndexReturnsFirstOrMinusOneFloat(TArray<float>& Values)
{
	Values.Add(10.0f);
}

bool ReadFindIndexReturnsFirstOrMinusOne(const TArray<int32>& Values)
{
	return Values.FindIndex(10) == 0 && Values.FindIndex(20) == 1 && Values.FindIndex(99) == -1;
}

bool ReadFindIndexReturnsFirstOrMinusOneBool(const TArray<bool>& Values)
{
	return Values.FindIndex(false) == 0 && Values.FindIndex(true) == 1;
}

bool ReadFindIndexReturnsFirstOrMinusOneFString(const TArray<FString>& Values)
{
	return Values.FindIndex("alpha") == 0 && Values.FindIndex("beta") == 1 && Values.FindIndex("omega") == -1;
}

bool ReadFindIndexReturnsFirstOrMinusOneFVector(const TArray<FVector>& Values)
{
	return Values.FindIndex(FVector(1.0f, 0.0f, 0.0f)) == 0
		&& Values.FindIndex(FVector(0.0f, 1.0f, 0.0f)) == 1
		&& Values.FindIndex(FVector(1.0f, 1.0f, 1.0f)) == -1;
}

bool ReadFindIndexReturnsFirstOrMinusOneFloat(const TArray<float>& Values)
{
	return Values.FindIndex(10.0f) == 0 && Values.FindIndex(20.0f) == 1 && Values.FindIndex(99.0f) == -1;
}

bool Verify_FindIndexReturnsFirstOrMinusOne()
{
	if (!FindIndexReturnsFirstOrMinusOne()) return false;
	if (!FindIndexReturnsFirstOrMinusOneBool()) return false;
	if (!FindIndexReturnsFirstOrMinusOneFString()) return false;
	if (!FindIndexReturnsFirstOrMinusOneFVector()) return false;
	if (!FindIndexReturnsFirstOrMinusOneFloat()) return false;
	TArray<int32> Arr_FindIndexReturnsFirstOrMinusOne;
	FillByFindIndexReturnsFirstOrMinusOne(Arr_FindIndexReturnsFirstOrMinusOne);
	if (!ReadFindIndexReturnsFirstOrMinusOne(Arr_FindIndexReturnsFirstOrMinusOne)) return false;
	MutateFindIndexReturnsFirstOrMinusOne(Arr_FindIndexReturnsFirstOrMinusOne);
	TArray<bool> Arr_FindIndexReturnsFirstOrMinusOneBool;
	FillByFindIndexReturnsFirstOrMinusOneBool(Arr_FindIndexReturnsFirstOrMinusOneBool);
	if (!ReadFindIndexReturnsFirstOrMinusOneBool(Arr_FindIndexReturnsFirstOrMinusOneBool)) return false;
	MutateFindIndexReturnsFirstOrMinusOneBool(Arr_FindIndexReturnsFirstOrMinusOneBool);
	TArray<FString> Arr_FindIndexReturnsFirstOrMinusOneFString;
	FillByFindIndexReturnsFirstOrMinusOneFString(Arr_FindIndexReturnsFirstOrMinusOneFString);
	if (!ReadFindIndexReturnsFirstOrMinusOneFString(Arr_FindIndexReturnsFirstOrMinusOneFString)) return false;
	MutateFindIndexReturnsFirstOrMinusOneFString(Arr_FindIndexReturnsFirstOrMinusOneFString);
	TArray<FVector> Arr_FindIndexReturnsFirstOrMinusOneFVector;
	FillByFindIndexReturnsFirstOrMinusOneFVector(Arr_FindIndexReturnsFirstOrMinusOneFVector);
	if (!ReadFindIndexReturnsFirstOrMinusOneFVector(Arr_FindIndexReturnsFirstOrMinusOneFVector)) return false;
	MutateFindIndexReturnsFirstOrMinusOneFVector(Arr_FindIndexReturnsFirstOrMinusOneFVector);
	TArray<float> Arr_FindIndexReturnsFirstOrMinusOneFloat;
	FillByFindIndexReturnsFirstOrMinusOneFloat(Arr_FindIndexReturnsFirstOrMinusOneFloat);
	if (!ReadFindIndexReturnsFirstOrMinusOneFloat(Arr_FindIndexReturnsFirstOrMinusOneFloat)) return false;
	MutateFindIndexReturnsFirstOrMinusOneFloat(Arr_FindIndexReturnsFirstOrMinusOneFloat);
	return true;
}
/** @end */

/**
 * @begin IndexAccessReadsAndWrites
 * @summary Operator [] reads and writes elements including const views.
 */
void FillByIndexAccessReadsAndWrites(TArray<int32>& Result)
{
	Result.Add(10);
	Result.Add(20);
	Result.Add(30);
	Result[1] = 99;
}

void FillByIndexAccessReadsAndWritesBool(TArray<bool>& Result)
{
	Result.Add(false);
	Result.Add(true);
	Result.Add(false);
	Result[1] = false;
}

void FillByIndexAccessReadsAndWritesFString(TArray<FString>& Result)
{
	Result.Add("alpha");
	Result.Add("beta");
	Result.Add("gamma");
	Result[1] = "omega";
}

void FillByIndexAccessReadsAndWritesFVector(TArray<FVector>& Result)
{
	Result.Add(FVector(1.0f, 0.0f, 0.0f));
	Result.Add(FVector(0.0f, 1.0f, 0.0f));
	Result.Add(FVector(0.0f, 0.0f, 1.0f));
	Result[1] = FVector(1.0f, 1.0f, 1.0f);
}

void FillByIndexAccessReadsAndWritesFloat(TArray<float>& Result)
{
	Result.Add(10.0f);
	Result.Add(20.0f);
	Result.Add(30.0f);
	Result[1] = 99.0f;
}

bool IndexAccessReadsAndWrites()
{
	TArray<int32> Values;
	Values.Add(1);
	Values.Add(2);
	int32& Mutable = Values[0];
	bool bFirstIsOne = Mutable == 1;
	Mutable = 9;
	int32 AfterWrite = Values[0];
	int32 Last = Values[1];
	const TArray<int32> ConstValues = Values;
	const int32& ConstFirst = ConstValues[0];
	TArray<FName> Names;
	Names.Add(FName("Alpha"));
	FName& NameAlias = Names[0];
	return bFirstIsOne && AfterWrite == 9 && Last == 2 && ConstFirst == 9 && NameAlias == FName("Alpha");
}

bool IndexAccessReadsAndWritesBool()
{
	TArray<bool> Values;
	Values.Add(false);
	Values.Add(true);
	bool& Mutable = Values[0];
	bool bFirstIsFalse = Mutable == false;
	Mutable = true;
	bool AfterWrite = Values[0];
	bool Last = Values[1];
	const TArray<bool> ConstValues = Values;
	const bool& ConstFirst = ConstValues[0];
	return bFirstIsFalse && AfterWrite == true && Last == true && ConstFirst == true;
}

bool IndexAccessReadsAndWritesFString()
{
	TArray<FString> Values;
	Values.Add("alpha");
	Values.Add("beta");
	FString& Mutable = Values[0];
	bool bFirstIsAlpha = Mutable == "alpha";
	Mutable = "gamma";
	FString AfterWrite = Values[0];
	FString Last = Values[1];
	const TArray<FString> ConstValues = Values;
	const FString& ConstFirst = ConstValues[0];
	return bFirstIsAlpha && AfterWrite == "gamma" && Last == "beta" && ConstFirst == "gamma";
}

bool IndexAccessReadsAndWritesFVector()
{
	TArray<FVector> Values;
	Values.Add(FVector(1.0f, 0.0f, 0.0f));
	Values.Add(FVector(0.0f, 1.0f, 0.0f));
	FVector& Mutable = Values[0];
	bool bFirstIsX = Mutable.Equals(FVector(1.0f, 0.0f, 0.0f));
	Mutable = FVector(0.0f, 0.0f, 1.0f);
	FVector AfterWrite = Values[0];
	FVector Last = Values[1];
	const TArray<FVector> ConstValues = Values;
	const FVector& ConstFirst = ConstValues[0];
	return bFirstIsX
		&& AfterWrite.Equals(FVector(0.0f, 0.0f, 1.0f))
		&& Last.Equals(FVector(0.0f, 1.0f, 0.0f))
		&& ConstFirst.Equals(FVector(0.0f, 0.0f, 1.0f));
}

bool IndexAccessReadsAndWritesFloat()
{
	TArray<float> Values;
	Values.Add(10.0f);
	Values.Add(20.0f);
	float& Mutable = Values[0];
	bool bFirstIsTen = Mutable == 10.0f;
	Mutable = 30.0f;
	float AfterWrite = Values[0];
	float Last = Values[1];
	const TArray<float> ConstValues = Values;
	const float& ConstFirst = ConstValues[0];
	return bFirstIsTen && AfterWrite == 30.0f && Last == 20.0f && ConstFirst == 30.0f;
}

void MutateIndexAccessReadsAndWrites(TArray<int32>& Values)
{
	Values[1] = 99;
}

void MutateIndexAccessReadsAndWritesBool(TArray<bool>& Values)
{
	Values[1] = false;
}

void MutateIndexAccessReadsAndWritesFString(TArray<FString>& Values)
{
	Values[1] = "omega";
}

void MutateIndexAccessReadsAndWritesFVector(TArray<FVector>& Values)
{
	Values[1] = FVector(1.0f, 1.0f, 1.0f);
}

void MutateIndexAccessReadsAndWritesFloat(TArray<float>& Values)
{
	Values[1] = 99.0f;
}

bool ReadIndexAccessReadsAndWrites(const TArray<int32>& Values)
{
	return Values.Num() == 3 && Values[0] == 10 && Values[1] == 20 && Values[2] == 30;
}

bool ReadIndexAccessReadsAndWritesBool(const TArray<bool>& Values)
{
	return Values.Num() == 3 && Values[0] == false && Values[1] == true && Values[2] == false;
}

bool ReadIndexAccessReadsAndWritesFString(const TArray<FString>& Values)
{
	return Values.Num() == 3 && Values[0] == "alpha" && Values[1] == "beta" && Values[2] == "gamma";
}

bool ReadIndexAccessReadsAndWritesFVector(const TArray<FVector>& Values)
{
	return Values.Num() == 3
		&& Values[0].Equals(FVector(1.0f, 0.0f, 0.0f))
		&& Values[1].Equals(FVector(0.0f, 1.0f, 0.0f))
		&& Values[2].Equals(FVector(0.0f, 0.0f, 1.0f));
}

bool ReadIndexAccessReadsAndWritesFloat(const TArray<float>& Values)
{
	return Values.Num() == 3 && Values[0] == 10.0f && Values[1] == 20.0f && Values[2] == 30.0f;
}

bool Verify_IndexAccessReadsAndWrites()
{
	if (!IndexAccessReadsAndWrites()) return false;
	if (!IndexAccessReadsAndWritesBool()) return false;
	if (!IndexAccessReadsAndWritesFString()) return false;
	if (!IndexAccessReadsAndWritesFVector()) return false;
	if (!IndexAccessReadsAndWritesFloat()) return false;
	TArray<int32> Arr_IndexAccessReadsAndWrites;
	FillByIndexAccessReadsAndWrites(Arr_IndexAccessReadsAndWrites);
	Arr_IndexAccessReadsAndWrites[1] = 20;
	if (!ReadIndexAccessReadsAndWrites(Arr_IndexAccessReadsAndWrites)) return false;
	MutateIndexAccessReadsAndWrites(Arr_IndexAccessReadsAndWrites);
	TArray<bool> Arr_IndexAccessReadsAndWritesBool;
	FillByIndexAccessReadsAndWritesBool(Arr_IndexAccessReadsAndWritesBool);
	Arr_IndexAccessReadsAndWritesBool[1] = true;
	if (!ReadIndexAccessReadsAndWritesBool(Arr_IndexAccessReadsAndWritesBool)) return false;
	MutateIndexAccessReadsAndWritesBool(Arr_IndexAccessReadsAndWritesBool);
	TArray<FString> Arr_IndexAccessReadsAndWritesFString;
	FillByIndexAccessReadsAndWritesFString(Arr_IndexAccessReadsAndWritesFString);
	Arr_IndexAccessReadsAndWritesFString[1] = "beta";
	if (!ReadIndexAccessReadsAndWritesFString(Arr_IndexAccessReadsAndWritesFString)) return false;
	MutateIndexAccessReadsAndWritesFString(Arr_IndexAccessReadsAndWritesFString);
	TArray<FVector> Arr_IndexAccessReadsAndWritesFVector;
	FillByIndexAccessReadsAndWritesFVector(Arr_IndexAccessReadsAndWritesFVector);
	Arr_IndexAccessReadsAndWritesFVector[1] = FVector(0.0f, 1.0f, 0.0f);
	if (!ReadIndexAccessReadsAndWritesFVector(Arr_IndexAccessReadsAndWritesFVector)) return false;
	MutateIndexAccessReadsAndWritesFVector(Arr_IndexAccessReadsAndWritesFVector);
	TArray<float> Arr_IndexAccessReadsAndWritesFloat;
	FillByIndexAccessReadsAndWritesFloat(Arr_IndexAccessReadsAndWritesFloat);
	Arr_IndexAccessReadsAndWritesFloat[1] = 20.0f;
	if (!ReadIndexAccessReadsAndWritesFloat(Arr_IndexAccessReadsAndWritesFloat)) return false;
	MutateIndexAccessReadsAndWritesFloat(Arr_IndexAccessReadsAndWritesFloat);
	return true;
}
/** @end */

/**
 * @begin LastValidIndex
 * @summary Last reads and writes elements indexed from the end.
 */
void FillByLastValidIndex(TArray<int32>& Result)
{
	Result.Add(10);
	Result.Add(20);
	Result.Add(30);
}

void FillByLastValidIndexBool(TArray<bool>& Result)
{
	Result.Add(false);
	Result.Add(true);
	Result.Add(false);
}

void FillByLastValidIndexFString(TArray<FString>& Result)
{
	Result.Add("alpha");
	Result.Add("beta");
	Result.Add("gamma");
}

void FillByLastValidIndexFVector(TArray<FVector>& Result)
{
	Result.Add(FVector(1.0f, 0.0f, 0.0f));
	Result.Add(FVector(0.0f, 1.0f, 0.0f));
	Result.Add(FVector(0.0f, 0.0f, 1.0f));
}

void FillByLastValidIndexFloat(TArray<float>& Result)
{
	Result.Add(10.0f);
	Result.Add(20.0f);
	Result.Add(30.0f);
}

bool LastValidIndex()
{
	TArray<int32> Values;
	Values.Add(10);
	Values.Add(20);
	Values.Add(30);
	int32& LastMut = Values.Last();
	bool bLastIsThirty = LastMut == 30;
	LastMut = 31;
	int32& FromEnd = Values.Last(1);
	const TArray<int32> ConstValues = Values;
	const int32& ConstLast = ConstValues.Last();
	const int32& ConstFromEnd = ConstValues.Last(1);
	return bLastIsThirty && Values[2] == 31 && FromEnd == 20 && ConstLast == 31 && ConstFromEnd == 20;
}

bool LastValidIndexBool()
{
	TArray<bool> Values;
	Values.Add(false);
	Values.Add(true);
	Values.Add(false);
	bool& LastMut = Values.Last();
	bool bLastIsFalse = LastMut == false;
	LastMut = true;
	bool& FromEnd = Values.Last(1);
	const TArray<bool> ConstValues = Values;
	const bool& ConstLast = ConstValues.Last();
	const bool& ConstFromEnd = ConstValues.Last(1);
	return bLastIsFalse && Values[2] == true && FromEnd == true && ConstLast == true && ConstFromEnd == true;
}

bool LastValidIndexFString()
{
	TArray<FString> Values;
	Values.Add("alpha");
	Values.Add("beta");
	Values.Add("gamma");
	FString& LastMut = Values.Last();
	bool bLastIsGamma = LastMut == "gamma";
	LastMut = "omega";
	FString& FromEnd = Values.Last(1);
	const TArray<FString> ConstValues = Values;
	const FString& ConstLast = ConstValues.Last();
	const FString& ConstFromEnd = ConstValues.Last(1);
	return bLastIsGamma && Values[2] == "omega" && FromEnd == "beta" && ConstLast == "omega" && ConstFromEnd == "beta";
}

bool LastValidIndexFVector()
{
	TArray<FVector> Values;
	Values.Add(FVector(1.0f, 0.0f, 0.0f));
	Values.Add(FVector(0.0f, 1.0f, 0.0f));
	Values.Add(FVector(0.0f, 0.0f, 1.0f));
	FVector& LastMut = Values.Last();
	bool bLastIsUp = LastMut.Equals(FVector(0.0f, 0.0f, 1.0f));
	LastMut = FVector(1.0f, 1.0f, 1.0f);
	FVector& FromEnd = Values.Last(1);
	const TArray<FVector> ConstValues = Values;
	const FVector& ConstLast = ConstValues.Last();
	const FVector& ConstFromEnd = ConstValues.Last(1);
	return bLastIsUp
		&& Values[2].Equals(FVector(1.0f, 1.0f, 1.0f))
		&& FromEnd.Equals(FVector(0.0f, 1.0f, 0.0f))
		&& ConstLast.Equals(FVector(1.0f, 1.0f, 1.0f))
		&& ConstFromEnd.Equals(FVector(0.0f, 1.0f, 0.0f));
}

bool LastValidIndexFloat()
{
	TArray<float> Values;
	Values.Add(10.0f);
	Values.Add(20.0f);
	Values.Add(30.0f);
	float& LastMut = Values.Last();
	bool bLastIsThirty = LastMut == 30.0f;
	LastMut = 31.0f;
	float& FromEnd = Values.Last(1);
	const TArray<float> ConstValues = Values;
	const float& ConstLast = ConstValues.Last();
	const float& ConstFromEnd = ConstValues.Last(1);
	return bLastIsThirty && Values[2] == 31.0f && FromEnd == 20.0f && ConstLast == 31.0f && ConstFromEnd == 20.0f;
}

void MutateLastValidIndex(TArray<int32>& Values)
{
	Values.Last() = 99;
}

void MutateLastValidIndexBool(TArray<bool>& Values)
{
	Values.Last() = true;
}

void MutateLastValidIndexFString(TArray<FString>& Values)
{
	Values.Last() = "omega";
}

void MutateLastValidIndexFVector(TArray<FVector>& Values)
{
	Values.Last() = FVector(9.0f, 9.0f, 9.0f);
}

void MutateLastValidIndexFloat(TArray<float>& Values)
{
	Values.Last() = 99.0f;
}

bool ReadLastValidIndex(const TArray<int32>& Values)
{
	return Values.Last() == 30 && Values.Last(1) == 20 && Values.Last(2) == 10;
}

bool ReadLastValidIndexBool(const TArray<bool>& Values)
{
	return Values.Last() == false && Values.Last(1) == true && Values.Last(2) == false;
}

bool ReadLastValidIndexFString(const TArray<FString>& Values)
{
	return Values.Last() == "gamma" && Values.Last(1) == "beta" && Values.Last(2) == "alpha";
}

bool ReadLastValidIndexFVector(const TArray<FVector>& Values)
{
	return Values.Last().Equals(FVector(0.0f, 0.0f, 1.0f))
		&& Values.Last(1).Equals(FVector(0.0f, 1.0f, 0.0f))
		&& Values.Last(2).Equals(FVector(1.0f, 0.0f, 0.0f));
}

bool ReadLastValidIndexFloat(const TArray<float>& Values)
{
	return Values.Last() == 30.0f && Values.Last(1) == 20.0f && Values.Last(2) == 10.0f;
}

bool Verify_LastValidIndex()
{
	if (!LastValidIndex()) return false;
	if (!LastValidIndexBool()) return false;
	if (!LastValidIndexFString()) return false;
	if (!LastValidIndexFVector()) return false;
	if (!LastValidIndexFloat()) return false;
	TArray<int32> Arr_LastValidIndex;
	FillByLastValidIndex(Arr_LastValidIndex);
	if (!ReadLastValidIndex(Arr_LastValidIndex)) return false;
	MutateLastValidIndex(Arr_LastValidIndex);
	TArray<bool> Arr_LastValidIndexBool;
	FillByLastValidIndexBool(Arr_LastValidIndexBool);
	if (!ReadLastValidIndexBool(Arr_LastValidIndexBool)) return false;
	MutateLastValidIndexBool(Arr_LastValidIndexBool);
	TArray<FString> Arr_LastValidIndexFString;
	FillByLastValidIndexFString(Arr_LastValidIndexFString);
	if (!ReadLastValidIndexFString(Arr_LastValidIndexFString)) return false;
	MutateLastValidIndexFString(Arr_LastValidIndexFString);
	TArray<FVector> Arr_LastValidIndexFVector;
	FillByLastValidIndexFVector(Arr_LastValidIndexFVector);
	if (!ReadLastValidIndexFVector(Arr_LastValidIndexFVector)) return false;
	MutateLastValidIndexFVector(Arr_LastValidIndexFVector);
	TArray<float> Arr_LastValidIndexFloat;
	FillByLastValidIndexFloat(Arr_LastValidIndexFloat);
	if (!ReadLastValidIndexFloat(Arr_LastValidIndexFloat)) return false;
	MutateLastValidIndexFloat(Arr_LastValidIndexFloat);
	return true;
}
/** @end */

/**
 * @begin NumCountsElements
 * @summary Num reports the current element count.
 */
void FillByNumCountsElements(TArray<int32>& Result)
{
	Result.Add(10);
	Result.Add(20);
	Result.Add(30);
}

void FillByNumCountsElementsBool(TArray<bool>& Result)
{
	Result.Add(false);
	Result.Add(true);
	Result.Add(false);
}

void FillByNumCountsElementsFString(TArray<FString>& Result)
{
	Result.Add("alpha");
	Result.Add("beta");
	Result.Add("gamma");
}

void FillByNumCountsElementsFVector(TArray<FVector>& Result)
{
	Result.Add(FVector(1.0f, 0.0f, 0.0f));
	Result.Add(FVector(0.0f, 1.0f, 0.0f));
	Result.Add(FVector(0.0f, 0.0f, 1.0f));
}

void FillByNumCountsElementsFloat(TArray<float>& Result)
{
	Result.Add(10.0f);
	Result.Add(20.0f);
	Result.Add(30.0f);
}

void MutateNumCountsElements(TArray<int32>& Values)
{
	Values.Add(30);
}

void MutateNumCountsElementsBool(TArray<bool>& Values)
{
	Values.Add(false);
}

void MutateNumCountsElementsFString(TArray<FString>& Values)
{
	Values.Add("gamma");
}

void MutateNumCountsElementsFVector(TArray<FVector>& Values)
{
	Values.Add(FVector(0.0f, 0.0f, 1.0f));
}

void MutateNumCountsElementsFloat(TArray<float>& Values)
{
	Values.Add(30.0f);
}

bool NumCountsElements()
{
	TArray<int32> Empty;
	TArray<int32> Values;
	Values.Add(1);
	Values.Add(2);
	return Empty.Num() == 0 && Values.Num() == 2;
}

bool NumCountsElementsBool()
{
	TArray<bool> Empty;
	TArray<bool> Values;
	Values.Add(false);
	Values.Add(true);
	return Empty.Num() == 0 && Values.Num() == 2;
}

bool NumCountsElementsFString()
{
	TArray<FString> Empty;
	TArray<FString> Values;
	Values.Add("alpha");
	Values.Add("beta");
	return Empty.Num() == 0 && Values.Num() == 2;
}

bool NumCountsElementsFVector()
{
	TArray<FVector> Empty;
	TArray<FVector> Values;
	Values.Add(FVector(1.0f, 0.0f, 0.0f));
	Values.Add(FVector(0.0f, 1.0f, 0.0f));
	return Empty.Num() == 0 && Values.Num() == 2
		&& Values[0].Equals(FVector(1.0f, 0.0f, 0.0f))
		&& Values[1].Equals(FVector(0.0f, 1.0f, 0.0f));
}

bool NumCountsElementsFloat()
{
	TArray<float> Empty;
	TArray<float> Values;
	Values.Add(10.0f);
	Values.Add(20.0f);
	return Empty.Num() == 0 && Values.Num() == 2;
}

bool ReadNumCountsElements(const TArray<int32>& Values)
{
	return Values.Num() == 3;
}

bool ReadNumCountsElementsBool(const TArray<bool>& Values)
{
	return Values.Num() == 3;
}

bool ReadNumCountsElementsFString(const TArray<FString>& Values)
{
	return Values.Num() == 3;
}

bool ReadNumCountsElementsFVector(const TArray<FVector>& Values)
{
	return Values.Num() == 3
		&& Values[0].Equals(FVector(1.0f, 0.0f, 0.0f))
		&& Values[1].Equals(FVector(0.0f, 1.0f, 0.0f))
		&& Values[2].Equals(FVector(0.0f, 0.0f, 1.0f));
}

bool ReadNumCountsElementsFloat(const TArray<float>& Values)
{
	return Values.Num() == 3;
}

bool Verify_NumCountsElements()
{
	if (!NumCountsElements()) return false;
	if (!NumCountsElementsBool()) return false;
	if (!NumCountsElementsFString()) return false;
	if (!NumCountsElementsFVector()) return false;
	if (!NumCountsElementsFloat()) return false;
	TArray<int32> Arr_NumCountsElements;
	FillByNumCountsElements(Arr_NumCountsElements);
	if (!ReadNumCountsElements(Arr_NumCountsElements)) return false;
	MutateNumCountsElements(Arr_NumCountsElements);
	TArray<bool> Arr_NumCountsElementsBool;
	FillByNumCountsElementsBool(Arr_NumCountsElementsBool);
	if (!ReadNumCountsElementsBool(Arr_NumCountsElementsBool)) return false;
	MutateNumCountsElementsBool(Arr_NumCountsElementsBool);
	TArray<FString> Arr_NumCountsElementsFString;
	FillByNumCountsElementsFString(Arr_NumCountsElementsFString);
	if (!ReadNumCountsElementsFString(Arr_NumCountsElementsFString)) return false;
	MutateNumCountsElementsFString(Arr_NumCountsElementsFString);
	TArray<FVector> Arr_NumCountsElementsFVector;
	FillByNumCountsElementsFVector(Arr_NumCountsElementsFVector);
	if (!ReadNumCountsElementsFVector(Arr_NumCountsElementsFVector)) return false;
	MutateNumCountsElementsFVector(Arr_NumCountsElementsFVector);
	TArray<float> Arr_NumCountsElementsFloat;
	FillByNumCountsElementsFloat(Arr_NumCountsElementsFloat);
	if (!ReadNumCountsElementsFloat(Arr_NumCountsElementsFloat)) return false;
	MutateNumCountsElementsFloat(Arr_NumCountsElementsFloat);
	return true;
}
/** @end */

/**
 * @begin PredicatesAndIndexEdgeCases
 * @summary IsEmpty, IsValidIndex, equality, and float index truncation.
 */
bool EqualityComparesElements()
{
	TArray<int32> Left;
	Left.Add(1);
	Left.Add(2);
	TArray<int32> Right;
	Right.Add(1);
	Right.Add(2);
	TArray<int32> EmptyLeft;
	TArray<int32> EmptyRight;
	TArray<int32> Different;
	Different.Add(1);
	return Left == Right && EmptyLeft == EmptyRight && !(Left == EmptyLeft) && !(Left == Different);
}

bool FloatIndexLast()
{
	TArray<int32> Values;
	Values.Add(10);
	Values.Add(20);
	Values.Add(30);
	return Values.Last(0.9f) == 30 && Values.Last(1.9f) == 20;
}

bool FloatIndexTruncation()
{
	TArray<int32> Half;
	Half.Add(1);
	if (Half[0.5f] != 1)
	{
		return false;
	}

	TArray<int32> Zero;
	Zero.Add(7);
	if (Zero[0.0f] != 7)
	{
		return false;
	}

	TArray<int32> Trunc;
	Trunc.Add(1);
	Trunc.Add(2);
	return Trunc[1.9f] == 2;
}

bool IsEmptyTracksNum()
{
	TArray<int32> Empty;
	TArray<int32> Values;
	Values.Add(1);
	return Empty.IsEmpty() && !Values.IsEmpty();
}

bool IsValidIndexMatchesBounds()
{
	TArray<int32> Empty;
	TArray<int32> Values;
	Values.Add(10);
	Values.Add(20);
	Values.Add(30);
	return !Empty.IsValidIndex(0) && !Empty.IsValidIndex(-1) && Values.IsValidIndex(0) && Values.IsValidIndex(2) && !Values.IsValidIndex(3);
}

bool Verify_PredicatesAndIndexEdgeCases()
{
	if (!EqualityComparesElements()) return false;
	if (!FloatIndexLast()) return false;
	if (!FloatIndexTruncation()) return false;
	if (!IsEmptyTracksNum()) return false;
	if (!IsValidIndexMatchesBounds()) return false;
	return true;
}
/** @end */
