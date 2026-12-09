/**
 * @summary Pure value TSet iterator and range-based for loop tests.
 * @topic Containers, TSet, GameHost, Positive, JIT, IteratorsAndForeach, IsolatedEngine
 */

/**
 * @begin ForEachElement
 * @summary Range-based for loops visit every set member across pure value types.
 */
void FillByForEachElement(TSet<int32>& Result)
{
	TSet<int32> Source;
	Source.Add(1);
	Source.Add(2);
	for (int32 Value : Source)
	{
		Result.Add(Value);
	}
}

void FillByForEachElementBool(TSet<bool>& Result)
{
	TSet<bool> Source;
	Source.Add(true);
	Source.Add(false);
	for (bool Value : Source)
	{
		Result.Add(Value);
	}
}

void FillByForEachElementFName(TSet<FName>& Result)
{
	TSet<FName> Source;
	Source.Add(FName("Red"));
	Source.Add(FName("Green"));
	for (FName Value : Source)
	{
		Result.Add(Value);
	}
}

void FillByForEachElementFString(TSet<FString>& Result)
{
	TSet<FString> Source;
	Source.Add("alpha");
	Source.Add("beta");
	for (FString Value : Source)
	{
		Result.Add(Value);
	}
}

void FillByForEachElementFVector(TSet<FVector>& Result)
{
	TSet<FVector> Source;
	Source.Add(FVector(1.0f, 0.0f, 0.0f));
	Source.Add(FVector(0.0f, 1.0f, 0.0f));
	for (FVector Value : Source)
	{
		Result.Add(Value);
	}
}

bool ForEachElement()
{
	TSet<int32> Values;
	Values.Add(1);
	Values.Add(2);
	int32 VisitCount = 0;
	int32 Sum = 0;
	for (int32 Value : Values)
	{
		VisitCount += 1;
		Sum += Value;
	}
	return VisitCount == 2 && Sum == 3;
}

bool ForEachElementBool()
{
	TSet<bool> Values;
	Values.Add(true);
	Values.Add(false);
	int32 VisitCount = 0;
	for (bool Value : Values)
	{
		if (!Values.Contains(Value))
		{
			return false;
		}
		VisitCount += 1;
	}
	return VisitCount == 2;
}

bool ForEachElementFName()
{
	TSet<FName> Values;
	Values.Add(FName("Red"));
	Values.Add(FName("Green"));
	int32 VisitCount = 0;
	for (FName Value : Values)
	{
		if (!Values.Contains(Value))
		{
			return false;
		}
		VisitCount += 1;
	}
	return VisitCount == 2;
}

bool ForEachElementFString()
{
	TSet<FString> Values;
	Values.Add("alpha");
	Values.Add("beta");
	int32 VisitCount = 0;
	for (FString Value : Values)
	{
		if (!Values.Contains(Value))
		{
			return false;
		}
		VisitCount += 1;
	}
	return VisitCount == 2;
}

bool ForEachElementFVector()
{
	TSet<FVector> Values;
	Values.Add(FVector(1.0f, 0.0f, 0.0f));
	Values.Add(FVector(0.0f, 1.0f, 0.0f));
	int32 VisitCount = 0;
	for (FVector Value : Values)
	{
		if (!Values.Contains(Value))
		{
			return false;
		}
		VisitCount += 1;
	}
	return VisitCount == 2;
}

void MutateForEachElement(TSet<int32>& Values)
{
	Values.Add(2);
}

void MutateForEachElementBool(TSet<bool>& Values)
{
	Values.Add(false);
}

void MutateForEachElementFName(TSet<FName>& Values)
{
	Values.Add(FName("Green"));
}

void MutateForEachElementFString(TSet<FString>& Values)
{
	Values.Add("beta");
}

void MutateForEachElementFVector(TSet<FVector>& Values)
{
	Values.Add(FVector(0.0f, 1.0f, 0.0f));
}

bool ReadForEachElement(const TSet<int32>& Values)
{
	int32 VisitCount = 0;
	int32 Sum = 0;
	for (int32 Value : Values)
	{
		if (!Values.Contains(Value))
		{
			return false;
		}
		VisitCount += 1;
		Sum += Value;
	}
	return VisitCount == 2 && Sum == 3;
}

bool ReadForEachElementBool(const TSet<bool>& Values)
{
	int32 VisitCount = 0;
	for (bool Value : Values)
	{
		if (!Values.Contains(Value))
		{
			return false;
		}
		VisitCount += 1;
	}
	return VisitCount == 2;
}

bool ReadForEachElementFName(const TSet<FName>& Values)
{
	int32 VisitCount = 0;
	for (FName Value : Values)
	{
		if (!Values.Contains(Value))
		{
			return false;
		}
		VisitCount += 1;
	}
	return VisitCount == 2;
}

bool ReadForEachElementFString(const TSet<FString>& Values)
{
	int32 VisitCount = 0;
	for (FString Value : Values)
	{
		if (!Values.Contains(Value))
		{
			return false;
		}
		VisitCount += 1;
	}
	return VisitCount == 2;
}

bool ReadForEachElementFVector(const TSet<FVector>& Values)
{
	int32 VisitCount = 0;
	for (FVector Value : Values)
	{
		if (!Values.Contains(Value))
		{
			return false;
		}
		VisitCount += 1;
	}
	return VisitCount == 2;
}

bool Verify_ForEachElement()
{
	if (!ForEachElement()) return false;
	if (!ForEachElementBool()) return false;
	if (!ForEachElementFName()) return false;
	if (!ForEachElementFString()) return false;
	if (!ForEachElementFVector()) return false;
	TSet<int32> Set_ForEachElement;
	FillByForEachElement(Set_ForEachElement);
	if (!ReadForEachElement(Set_ForEachElement)) return false;
	MutateForEachElement(Set_ForEachElement);
	TSet<bool> Set_ForEachElementBool;
	FillByForEachElementBool(Set_ForEachElementBool);
	if (!ReadForEachElementBool(Set_ForEachElementBool)) return false;
	MutateForEachElementBool(Set_ForEachElementBool);
	TSet<FName> Set_ForEachElementFName;
	FillByForEachElementFName(Set_ForEachElementFName);
	if (!ReadForEachElementFName(Set_ForEachElementFName)) return false;
	MutateForEachElementFName(Set_ForEachElementFName);
	TSet<FString> Set_ForEachElementFString;
	FillByForEachElementFString(Set_ForEachElementFString);
	if (!ReadForEachElementFString(Set_ForEachElementFString)) return false;
	MutateForEachElementFString(Set_ForEachElementFString);
	TSet<FVector> Set_ForEachElementFVector;
	FillByForEachElementFVector(Set_ForEachElementFVector);
	if (!ReadForEachElementFVector(Set_ForEachElementFVector)) return false;
	MutateForEachElementFVector(Set_ForEachElementFVector);
	return true;
}
/** @end */

/**
 * @begin IteratorOperations
 * @summary Mutable and const iterators handle empty sets, copy construction, Proceed, and walk.
 */
bool ConstIteratorProduced()
{
	TSet<int32> Values;
	Values.Add(1);
	const TSet<int32> ConstValues = Values;
	TSetConstIterator<int32> It = ConstValues.Iterator();
	return It.CanProceed;
}

bool CopyConstructedConstIterator()
{
	TSet<int32> Values;
	Values.Add(1);
	const TSet<int32> ConstValues = Values;
	TSetConstIterator<int32> Other = ConstValues.Iterator();
	TSetConstIterator<int32> It(Other);
	return It.CanProceed;
}

bool CopyConstructedIteratorPreserves()
{
	TSet<int32> Values;
	Values.Add(1);
	TSetIterator<int32> Other = Values.Iterator();
	TSetIterator<int32> It(Other);
	return It.CanProceed && Other.CanProceed;
}

bool EmptyIteratorCannotProceed()
{
	TSet<int32> Empty;
	TSetIterator<int32> EmptyIt = Empty.Iterator();
	return !EmptyIt.CanProceed;
}

bool IteratorProceed()
{
	TSet<int32> Values;
	Values.Add(1);
	Values.Add(2);
	TSetIterator<int32> It = Values.Iterator();
	bool bCanEnter = It.CanProceed;
	const int32& First = It.Proceed();
	bool bCanContinue = It.CanProceed;
	const int32& Second = It.Proceed();
	bool bExhausted = !It.CanProceed;
	return bCanEnter
		&& (First == 1 || First == 2)
		&& bCanContinue
		&& (Second == 1 || Second == 2)
		&& Second != First
		&& bExhausted;
}

bool IteratorProduced()
{
	TSet<int32> Values;
	Values.Add(1);
	TSetIterator<int32> It = Values.Iterator();
	return It.CanProceed;
}

bool IteratorWalk()
{
	TSet<int32> Empty;
	TSetIterator<int32> EmptyIt = Empty.Iterator();
	TSet<int32> Values;
	Values.Add(1);
	TSetIterator<int32> It = Values.Iterator();
	return !EmptyIt.CanProceed && It.CanProceed;
}

bool Verify_IteratorOperations()
{
	if (!ConstIteratorProduced()) return false;
	if (!CopyConstructedConstIterator()) return false;
	if (!CopyConstructedIteratorPreserves()) return false;
	if (!EmptyIteratorCannotProceed()) return false;
	if (!IteratorProceed()) return false;
	if (!IteratorProduced()) return false;
	if (!IteratorWalk()) return false;
	return true;
}
/** @end */
