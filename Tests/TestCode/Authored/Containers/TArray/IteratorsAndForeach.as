/**
 * @summary Pure value TArray iterator and range-based for loop tests.
 * @topic Containers, TArray, GameHost, Positive, JIT, IteratorsAndForeach
 */

/**
 * @begin ConstIteratorWalk
 * @summary ConstIterator traverses elements in order across pure value types.
 */
bool ConstIteratorWalk()
{
	TArray<int32> Values;
	Values.Add(10);
	Values.Add(20);
	const TArray<int32> ConstValues = Values;
	TArrayConstIterator<int32> ConstIterator = ConstValues.Iterator();
	const int32& First = ConstIterator.Proceed();
	const int32& Second = ConstIterator.Proceed();
	return First == 10 && Second == 20 && !ConstIterator.CanProceed;
}

bool ConstIteratorWalkBool()
{
	TArray<bool> Values;
	Values.Add(false);
	Values.Add(true);
	const TArray<bool> ConstValues = Values;
	TArrayConstIterator<bool> ConstIterator = ConstValues.Iterator();
	const bool& First = ConstIterator.Proceed();
	const bool& Second = ConstIterator.Proceed();
	return First == false && Second == true && !ConstIterator.CanProceed;
}

bool ConstIteratorWalkFString()
{
	TArray<FString> Values;
	Values.Add("alpha");
	Values.Add("beta");
	const TArray<FString> ConstValues = Values;
	TArrayConstIterator<FString> ConstIterator = ConstValues.Iterator();
	const FString& First = ConstIterator.Proceed();
	const FString& Second = ConstIterator.Proceed();
	return First == "alpha" && Second == "beta" && !ConstIterator.CanProceed;
}

bool ConstIteratorWalkFVector()
{
	TArray<FVector> Values;
	Values.Add(FVector(1.0f, 0.0f, 0.0f));
	Values.Add(FVector(0.0f, 1.0f, 0.0f));
	const TArray<FVector> ConstValues = Values;
	TArrayConstIterator<FVector> ConstIterator = ConstValues.Iterator();
	const FVector& First = ConstIterator.Proceed();
	const FVector& Second = ConstIterator.Proceed();
	return First.Equals(FVector(1.0f, 0.0f, 0.0f)) && Second.Equals(FVector(0.0f, 1.0f, 0.0f)) && !ConstIterator.CanProceed;
}

bool ConstIteratorWalkFloat()
{
	TArray<float> Values;
	Values.Add(10.0f);
	Values.Add(20.0f);
	const TArray<float> ConstValues = Values;
	TArrayConstIterator<float> ConstIterator = ConstValues.Iterator();
	const float& First = ConstIterator.Proceed();
	const float& Second = ConstIterator.Proceed();
	return First == 10.0f && Second == 20.0f && !ConstIterator.CanProceed;
}

void FillByConstIteratorWalk(TArray<int32>& Result)
{
	Result.Add(1);
	Result.Add(2);
	Result.Add(3);
	TArrayIterator<int32> Iterator = Result.Iterator();
	while (Iterator.CanProceed)
	{
		Iterator.Proceed();
	}
}

void FillByConstIteratorWalkBool(TArray<bool>& Result)
{
	Result.Add(false);
	Result.Add(true);
	TArrayIterator<bool> Iterator = Result.Iterator();
	while (Iterator.CanProceed)
	{
		Iterator.Proceed();
	}
}

void FillByConstIteratorWalkFString(TArray<FString>& Result)
{
	Result.Add("alpha");
	Result.Add("beta");
	TArrayIterator<FString> Iterator = Result.Iterator();
	while (Iterator.CanProceed)
	{
		Iterator.Proceed();
	}
}

void FillByConstIteratorWalkFVector(TArray<FVector>& Result)
{
	Result.Add(FVector(1.0f, 0.0f, 0.0f));
	Result.Add(FVector(0.0f, 1.0f, 0.0f));
	TArrayIterator<FVector> Iterator = Result.Iterator();
	while (Iterator.CanProceed)
	{
		Iterator.Proceed();
	}
}

void FillByConstIteratorWalkFloat(TArray<float>& Result)
{
	Result.Add(1.0f);
	Result.Add(2.0f);
	TArrayIterator<float> Iterator = Result.Iterator();
	while (Iterator.CanProceed)
	{
		Iterator.Proceed();
	}
}

void MutateConstIteratorWalk(TArray<int32>& Values)
{
	TArrayIterator<int32> Iterator = Values.Iterator();
	while (Iterator.CanProceed)
	{
		Iterator.Proceed();
	}
}

void MutateConstIteratorWalkBool(TArray<bool>& Values)
{
	TArrayIterator<bool> Iterator = Values.Iterator();
	while (Iterator.CanProceed)
	{
		Iterator.Proceed();
	}
}

void MutateConstIteratorWalkFString(TArray<FString>& Values)
{
	TArrayIterator<FString> Iterator = Values.Iterator();
	while (Iterator.CanProceed)
	{
		Iterator.Proceed();
	}
}

void MutateConstIteratorWalkFVector(TArray<FVector>& Values)
{
	TArrayIterator<FVector> Iterator = Values.Iterator();
	while (Iterator.CanProceed)
	{
		Iterator.Proceed();
	}
}

void MutateConstIteratorWalkFloat(TArray<float>& Values)
{
	TArrayIterator<float> Iterator = Values.Iterator();
	while (Iterator.CanProceed)
	{
		Iterator.Proceed();
	}
}

bool ReadConstIteratorWalk(const TArray<int32>& Values)
{
	TArrayConstIterator<int32> ConstIterator = Values.Iterator();
	const int32& First = ConstIterator.Proceed();
	const int32& Second = ConstIterator.Proceed();
	const int32& Third = ConstIterator.Proceed();
	return First == 1 && Second == 2 && Third == 3 && !ConstIterator.CanProceed;
}

bool ReadConstIteratorWalkBool(const TArray<bool>& Values)
{
	TArrayConstIterator<bool> ConstIterator = Values.Iterator();
	const bool& First = ConstIterator.Proceed();
	const bool& Second = ConstIterator.Proceed();
	return First == false && Second == true && !ConstIterator.CanProceed;
}

bool ReadConstIteratorWalkFString(const TArray<FString>& Values)
{
	TArrayConstIterator<FString> ConstIterator = Values.Iterator();
	const FString& First = ConstIterator.Proceed();
	const FString& Second = ConstIterator.Proceed();
	return First == "alpha" && Second == "beta" && !ConstIterator.CanProceed;
}

bool ReadConstIteratorWalkFVector(const TArray<FVector>& Values)
{
	TArrayConstIterator<FVector> ConstIterator = Values.Iterator();
	const FVector& First = ConstIterator.Proceed();
	const FVector& Second = ConstIterator.Proceed();
	return First.Equals(FVector(1.0f, 0.0f, 0.0f)) && Second.Equals(FVector(0.0f, 1.0f, 0.0f)) && !ConstIterator.CanProceed;
}

bool ReadConstIteratorWalkFloat(const TArray<float>& Values)
{
	TArrayConstIterator<float> ConstIterator = Values.Iterator();
	const float& First = ConstIterator.Proceed();
	const float& Second = ConstIterator.Proceed();
	return First == 1.0f && Second == 2.0f && !ConstIterator.CanProceed;
}

bool Verify_ConstIteratorWalk()
{
	if (!ConstIteratorWalk()) return false;
	if (!ConstIteratorWalkBool()) return false;
	if (!ConstIteratorWalkFString()) return false;
	if (!ConstIteratorWalkFVector()) return false;
	if (!ConstIteratorWalkFloat()) return false;
	TArray<int32> Arr_ConstIteratorWalk;
	FillByConstIteratorWalk(Arr_ConstIteratorWalk);
	if (!ReadConstIteratorWalk(Arr_ConstIteratorWalk)) return false;
	MutateConstIteratorWalk(Arr_ConstIteratorWalk);
	TArray<bool> Arr_ConstIteratorWalkBool;
	FillByConstIteratorWalkBool(Arr_ConstIteratorWalkBool);
	if (!ReadConstIteratorWalkBool(Arr_ConstIteratorWalkBool)) return false;
	MutateConstIteratorWalkBool(Arr_ConstIteratorWalkBool);
	TArray<FString> Arr_ConstIteratorWalkFString;
	FillByConstIteratorWalkFString(Arr_ConstIteratorWalkFString);
	if (!ReadConstIteratorWalkFString(Arr_ConstIteratorWalkFString)) return false;
	MutateConstIteratorWalkFString(Arr_ConstIteratorWalkFString);
	TArray<FVector> Arr_ConstIteratorWalkFVector;
	FillByConstIteratorWalkFVector(Arr_ConstIteratorWalkFVector);
	if (!ReadConstIteratorWalkFVector(Arr_ConstIteratorWalkFVector)) return false;
	MutateConstIteratorWalkFVector(Arr_ConstIteratorWalkFVector);
	TArray<float> Arr_ConstIteratorWalkFloat;
	FillByConstIteratorWalkFloat(Arr_ConstIteratorWalkFloat);
	if (!ReadConstIteratorWalkFloat(Arr_ConstIteratorWalkFloat)) return false;
	MutateConstIteratorWalkFloat(Arr_ConstIteratorWalkFloat);
	return true;
}
/** @end */

/**
 * @begin IteratorOperations
 * @summary Mutable and const iterators handle empty arrays, Proceed, and assignment.
 */
bool EmptyConstIteratorCannotProceed()
{
	TArray<int32> Empty;
	const TArray<int32> ConstEmpty = Empty;
	TArrayConstIterator<int32> EmptyIt = ConstEmpty.Iterator();
	TArray<int32> Values;
	Values.Add(1);
	Values.Add(2);
	const TArray<int32> ConstValues = Values;
	TArrayConstIterator<int32> ConstIterator = ConstValues.Iterator();
	bool bPopulatedCanProceed = ConstIterator.CanProceed;
	ConstIterator.Proceed();
	bool bMidCanProceed = ConstIterator.CanProceed;
	ConstIterator.Proceed();
	return !EmptyIt.CanProceed && bPopulatedCanProceed && bMidCanProceed && !ConstIterator.CanProceed;
}

bool EmptyIteratorCannotProceed()
{
	TArray<int32> Empty;
	TArrayIterator<int32> EmptyIt = Empty.Iterator();
	TArray<int32> Values;
	Values.Add(1);
	TArrayIterator<int32> Iterator = Values.Iterator();
	bool bPopulatedCanProceed = Iterator.CanProceed;
	Iterator.Proceed();
	return !EmptyIt.CanProceed && bPopulatedCanProceed && !Iterator.CanProceed;
}

bool IteratorAssign()
{
	TArray<int32> Values;
	Values.Add(1);
	Values.Add(2);
	TArrayIterator<int32> Iterator;
	TArrayIterator<int32> Other = Values.Iterator();
	Iterator = Other;
	const TArray<int32> ConstValues = Values;
	TArrayConstIterator<int32> ConstIterator;
	TArrayConstIterator<int32> ConstOther = ConstValues.Iterator();
	ConstIterator = ConstOther;
	return Iterator.CanProceed && Other.CanProceed && ConstIterator.CanProceed && ConstOther.CanProceed;
}

bool IteratorProceed()
{
	TArray<int32> Values;
	Values.Add(10);
	Values.Add(20);
	TArrayIterator<int32> Iterator = Values.Iterator();
	int32& First = Iterator.Proceed();
	bool bFirstIsTen = First == 10;
	First = 11;
	bool bCanContinue = Iterator.CanProceed;
	int32& Second = Iterator.Proceed();
	return bFirstIsTen && Values[0] == 11 && bCanContinue && Second == 20 && !Iterator.CanProceed;
}

bool IteratorWalk()
{
	TArray<int32> Empty;
	TArrayIterator<int32> EmptyIt = Empty.Iterator();
	TArray<int32> Values;
	Values.Add(10);
	Values.Add(20);
	TArrayIterator<int32> Other = Values.Iterator();
	TArrayIterator<int32> Iterator(Other);
	const TArray<int32> ConstValues = Values;
	TArrayConstIterator<int32> ConstOther = ConstValues.Iterator();
	TArrayConstIterator<int32> ConstIterator(ConstOther);
	return !EmptyIt.CanProceed && Iterator.CanProceed && Other.CanProceed && ConstIterator.CanProceed;
}

bool Verify_IteratorOperations()
{
	if (!EmptyConstIteratorCannotProceed()) return false;
	if (!EmptyIteratorCannotProceed()) return false;
	if (!IteratorAssign()) return false;
	if (!IteratorProceed()) return false;
	if (!IteratorWalk()) return false;
	return true;
}
/** @end */

/**
 * @begin ForEachElement
 * @summary Range-based for loops iterate and mutate elements across pure value types.
 */
void FillByForEachElement(TArray<int32>& Result)
{
	TArray<int32> Source;
	Source.Add(10);
	Source.Add(20);
	Source.Add(30);
	for (int32 Value : Source)
	{
		Result.Add(Value);
	}
}

void FillByForEachElementBool(TArray<bool>& Result)
{
	TArray<bool> Source;
	Source.Add(false);
	Source.Add(true);
	Source.Add(false);
	for (bool Value : Source)
	{
		Result.Add(Value);
	}
}

void FillByForEachElementFString(TArray<FString>& Result)
{
	TArray<FString> Source;
	Source.Add("alpha");
	Source.Add("beta");
	Source.Add("gamma");
	for (FString Value : Source)
	{
		Result.Add(Value);
	}
}

void FillByForEachElementFVector(TArray<FVector>& Result)
{
	TArray<FVector> Source;
	Source.Add(FVector(1.0f, 0.0f, 0.0f));
	Source.Add(FVector(0.0f, 1.0f, 0.0f));
	Source.Add(FVector(0.0f, 0.0f, 1.0f));
	for (FVector Value : Source)
	{
		Result.Add(Value);
	}
}

void FillByForEachElementFloat(TArray<float>& Result)
{
	TArray<float> Source;
	Source.Add(10.0f);
	Source.Add(20.0f);
	Source.Add(30.0f);
	for (float Value : Source)
	{
		Result.Add(Value);
	}
}

bool ForEachElement()
{
	TArray<int32> Values;
	Values.Add(10);
	Values.Add(20);
	Values.Add(30);
	int32 MutableSum = 0;
	for (int32& Value : Values)
	{
		MutableSum += Value;
	}
	int32 ConstSum = 0;
	const TArray<int32> ConstValues = Values;
	for (const int32& Value : ConstValues)
	{
		ConstSum += Value;
	}
	int32 IndexedMutable = 0;
	for (int Index = 0; Index < Values.Num(); ++Index)
	{
		int32& Value = Values[Index];
		IndexedMutable += Value + Index;
	}
	int32 IndexedConst = 0;
	for (int Index = 0; Index < ConstValues.Num(); ++Index)
	{
		const int32& Value = ConstValues[Index];
		IndexedConst += Value + Index;
	}
	return MutableSum == 60 && ConstSum == 60 && IndexedMutable == 63 && IndexedConst == 63;
}

bool ForEachElementBool()
{
	TArray<bool> Values;
	Values.Add(false);
	Values.Add(true);
	Values.Add(false);
	int32 MutableCount = 0;
	for (bool& Value : Values)
	{
		if (Value)
		{
			MutableCount += 1;
		}
	}
	int32 ConstCount = 0;
	const TArray<bool> ConstValues = Values;
	for (const bool& Value : ConstValues)
	{
		ConstCount += 1;
	}
	int32 IndexedCount = 0;
	for (int Index = 0; Index < Values.Num(); ++Index)
	{
		bool& Value = Values[Index];
		IndexedCount += Index + 1;
	}
	return MutableCount == 1 && ConstCount == 3 && IndexedCount == 6;
}

bool ForEachElementFString()
{
	TArray<FString> Values;
	Values.Add("alpha");
	Values.Add("beta");
	Values.Add("gamma");
	FString MutableJoined = "";
	for (FString& Value : Values)
	{
		MutableJoined += Value;
	}
	FString ConstJoined = "";
	const TArray<FString> ConstValues = Values;
	for (const FString& Value : ConstValues)
	{
		ConstJoined += Value;
	}
	int32 IndexedCount = 0;
	for (int Index = 0; Index < Values.Num(); ++Index)
	{
		FString& Value = Values[Index];
		IndexedCount += Index + 1;
	}
	return MutableJoined == "alphabetagamma" && ConstJoined == "alphabetagamma" && IndexedCount == 6;
}

bool ForEachElementFVector()
{
	TArray<FVector> Values;
	Values.Add(FVector(1.0f, 0.0f, 0.0f));
	Values.Add(FVector(0.0f, 1.0f, 0.0f));
	Values.Add(FVector(0.0f, 0.0f, 1.0f));
	int32 MutableCount = 0;
	for (FVector& Value : Values)
	{
		if (Value.Equals(Values[MutableCount]))
		{
			MutableCount += 1;
		}
	}
	int32 ConstCount = 0;
	const TArray<FVector> ConstValues = Values;
	for (const FVector& Value : ConstValues)
	{
		ConstCount += 1;
	}
	int32 IndexedCount = 0;
	for (int Index = 0; Index < Values.Num(); ++Index)
	{
		FVector& Value = Values[Index];
		IndexedCount += Index + 1;
	}
	return MutableCount == 3 && ConstCount == 3 && IndexedCount == 6
		&& Values[0].Equals(FVector(1.0f, 0.0f, 0.0f));
}

bool ForEachElementFloat()
{
	TArray<float> Values;
	Values.Add(10.0f);
	Values.Add(20.0f);
	Values.Add(30.0f);
	float MutableSum = 0.0f;
	for (float& Value : Values)
	{
		MutableSum += Value;
	}
	float ConstSum = 0.0f;
	const TArray<float> ConstValues = Values;
	for (const float& Value : ConstValues)
	{
		ConstSum += Value;
	}
	float IndexedMutable = 0.0f;
	for (int Index = 0; Index < Values.Num(); ++Index)
	{
		float& Value = Values[Index];
		IndexedMutable += Value + float(Index);
	}
	return MutableSum == 60.0f && ConstSum == 60.0f && IndexedMutable == 63.0f;
}

int ForeachOverArray()
{
	TArray<int> Values;
	Values.Add(1);
	Values.Add(2);
	Values.Add(3);
	int Total = 0;
	for (int Value : Values)
	{
		Total += Value;
	}
	return Total;
}

void MutateForEachElement(TArray<int32>& Values)
{
	for (int32& Value : Values)
	{
		Value *= 2;
	}
}

void MutateForEachElementBool(TArray<bool>& Values)
{
	for (bool& Value : Values)
	{
		Value = !Value;
	}
}

void MutateForEachElementFString(TArray<FString>& Values)
{
	for (FString& Value : Values)
	{
		Value = Value + "!";
	}
}

void MutateForEachElementFVector(TArray<FVector>& Values)
{
	for (FVector& Value : Values)
	{
		Value *= 2.0f;
	}
}

void MutateForEachElementFloat(TArray<float>& Values)
{
	for (float& Value : Values)
	{
		Value *= 2.0f;
	}
}

bool ReadForEachElement(const TArray<int32>& Values)
{
	int32 Sum = 0;
	for (const int32& Value : Values)
	{
		Sum += Value;
	}
	return Sum == 60;
}

bool ReadForEachElementBool(const TArray<bool>& Values)
{
	int32 Count = 0;
	for (const bool& Value : Values)
	{
		Count += 1;
	}
	return Count == 3;
}

bool ReadForEachElementFString(const TArray<FString>& Values)
{
	int32 Count = 0;
	for (const FString& Value : Values)
	{
		Count += 1;
	}
	return Count == 3;
}

bool ReadForEachElementFVector(const TArray<FVector>& Values)
{
	int32 Count = 0;
	for (const FVector& Value : Values)
	{
		Count += 1;
	}
	return Count == 3;
}

bool ReadForEachElementFloat(const TArray<float>& Values)
{
	float Sum = 0.0f;
	for (const float& Value : Values)
	{
		Sum += Value;
	}
	return Sum == 60.0f;
}

bool Verify_ForEachElement()
{
	if (!ForEachElement()) return false;
	if (!ForEachElementBool()) return false;
	if (!ForEachElementFString()) return false;
	if (!ForEachElementFVector()) return false;
	if (!ForEachElementFloat()) return false;
	ForeachOverArray();
	TArray<int32> Arr_ForEachElement;
	FillByForEachElement(Arr_ForEachElement);
	if (!ReadForEachElement(Arr_ForEachElement)) return false;
	MutateForEachElement(Arr_ForEachElement);
	TArray<bool> Arr_ForEachElementBool;
	FillByForEachElementBool(Arr_ForEachElementBool);
	if (!ReadForEachElementBool(Arr_ForEachElementBool)) return false;
	MutateForEachElementBool(Arr_ForEachElementBool);
	TArray<FString> Arr_ForEachElementFString;
	FillByForEachElementFString(Arr_ForEachElementFString);
	if (!ReadForEachElementFString(Arr_ForEachElementFString)) return false;
	MutateForEachElementFString(Arr_ForEachElementFString);
	TArray<FVector> Arr_ForEachElementFVector;
	FillByForEachElementFVector(Arr_ForEachElementFVector);
	if (!ReadForEachElementFVector(Arr_ForEachElementFVector)) return false;
	MutateForEachElementFVector(Arr_ForEachElementFVector);
	TArray<float> Arr_ForEachElementFloat;
	FillByForEachElementFloat(Arr_ForEachElementFloat);
	if (!ReadForEachElementFloat(Arr_ForEachElementFloat)) return false;
	MutateForEachElementFloat(Arr_ForEachElementFloat);
	return true;
}
/** @end */
