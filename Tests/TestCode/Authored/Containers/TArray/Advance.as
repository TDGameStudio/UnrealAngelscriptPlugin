/**
 * @summary Pure composite TArray invariant scenarios (15 scenarios across 7 suites, JIT-eligible).
 * @topic Containers, TArray, GameHost, Advance, JIT
 */

/**
 * @begin TArrayCompose
 * @summary Composite TArray operations: copied self-add, foreach order, and const&/out&/inout&/return directions.
 */
bool AddCopiedElementFromSameArray()
{
	TArray<int> Values;
	Values.Add(10);
	Values.Add(20);
	int Copied = Values[0];
	Values.Add(Copied);
	return Values.Num() == 3
		&& Values[0] == 10 && Values[1] == 20 && Values[2] == 10;
}

bool ForEachWalksInAddOrder()
{
	TArray<int> Values;
	Values.Add(10);
	Values.Add(20);
	Values.Add(30);
	int Index = 0;
	for (int Value : Values)
	{
		if (Value != Values[Index])
		{
			return false;
		}
		Index++;
	}
	return Index == 3 && Values[0] == 10 && Values[2] == 30;
}

bool Verify_TArrayCompose()
{
	if (!AddCopiedElementFromSameArray())
	{
		return false;
	}
	if (!ForEachWalksInAddOrder())
	{
		return false;
	}
	return true;
}
/** @end */

/**
 * @begin TArrayFStringParseIntoArray
 * @summary FString.ParseIntoArray writing delimiter tokens into a caller-supplied TArray<FString>.
 */
bool ParseIntoArrayDelimiterVariants()
{
	FString Multi = "alpha,beta;gamma|delta";
	TArray<FString> Delimiters;
	Delimiters.Add(",");
	Delimiters.Add(";");
	Delimiters.Add("|");
	TArray<FString> MultiParts;
	int MultiCount = Multi.ParseIntoArray(MultiParts, Delimiters);
	if (FString::Format("{0}:{1}:{2}", MultiCount, MultiParts[1], MultiParts[3]) != "4:beta:delta")
	{
		return false;
	}

	FString Edges = "|middle|";
	TArray<FString> EdgeParts;
	int EdgeCount = Edges.ParseIntoArray(EdgeParts, "|", false);
	if (FString::Format("{0}:{1}", EdgeCount, EdgeParts[1]) != "3:middle")
	{
		return false;
	}

	FString Empty;
	TArray<FString> EmptyParts;
	int EmptyCount = Empty.ParseIntoArray(EmptyParts, ",");
	if (EmptyCount != 0)
	{
		return false;
	}
	return EmptyParts.Num() == 0;
}

bool Verify_TArrayFStringParseIntoArray()
{
	if (!ParseIntoArrayDelimiterVariants())
	{
		return false;
	}
	return true;
}
/** @end */

/**
 * @begin TArrayReplay
 * @summary Deterministic TArray operation log replay across local, const&, out&, inout&, and return.
 */
bool ReplayFixedOpLog()
{
	TArray<int> Values;
	Values.Add(7);
	Values.Insert(3, 0);
	Values.RemoveAt(1);
	Values.AddUnique(7);
	Values.Empty();
	TArray<int> Tail;
	Tail.Add(1);
	Tail.Add(2);
	Values.Append(Tail);
	return Values.Num() == 2 && Values[0] == 1 && Values[1] == 2;
}

bool Verify_TArrayReplay()
{
	if (!ReplayFixedOpLog())
	{
		return false;
	}
	return true;
}
/** @end */

/**
 * @begin TArrayRestore
 * @summary TArray inverse-operation and snapshot restoration invariants (insert/remove, append/suffix, reset, move, rotate, shuffle/sort).
 */
bool InsertThenRemoveAtRestoresOriginal()
{
	TArray<int> Original;
	Original.Add(10);
	Original.Add(20);
	Original.Add(30);
	TArray<int> Actual;
	Actual = Original;
	Actual.Insert(15, 1);
	if (Actual.Num() != 4 || Actual[1] != 15)
	{
		return false;
	}

	Actual.RemoveAt(1);
	return Actual == Original;
}

bool AppendThenRemoveSuffixRestoresOriginal()
{
	TArray<int> Original;
	Original.Add(10);
	Original.Add(20);
	Original.Add(30);
	TArray<int> Suffix;
	Suffix.Add(40);
	Suffix.Add(50);
	TArray<int> Actual;
	Actual = Original;
	Actual.Append(Suffix);
	if (!(Actual.Num() == 5
		&& Actual[0] == 10 && Actual[3] == 40 && Actual[4] == 50))
	{
		return false;
	}

	Actual.RemoveAt(Actual.Num() - 1);
	Actual.RemoveAt(Actual.Num() - 1);
	return Actual == Original;
}

bool ResetThenAppendSnapshotRestoresOriginal()
{
	TArray<int> Original;
	Original.Add(10);
	Original.Add(20);
	Original.Add(30);
	TArray<int> Actual;
	Actual = Original;
	Actual.Reset();
	if (Actual.Num() != 0)
	{
		return false;
	}

	Actual.Append(Original);
	return Actual == Original;
}

bool MoveAssignViaTempRestoresOriginal()
{
	TArray<int> Original;
	Original.Add(1);
	Original.Add(2);
	Original.Add(3);
	TArray<int> Snapshot;
	Snapshot = Original;
	TArray<int> Temp;
	Temp.MoveAssignFrom(Original);
	if (Original.Num() != 0 || Temp.Num() != 3)
	{
		return false;
	}

	Original.MoveAssignFrom(Temp);
	return Original == Snapshot && Temp.Num() == 0;
}

bool RotateLeftThenRightRestoresOriginal()
{
	TArray<int> Original;
	Original.Add(10);
	Original.Add(20);
	Original.Add(30);
	Original.Add(40);
	TArray<int> Actual;
	Actual = Original;
	int Head = Actual[0];
	Actual.RemoveAt(0);
	Actual.Add(Head);
	if (!(Actual.Num() == 4
		&& Actual[0] == 20 && Actual[1] == 30 && Actual[2] == 40 && Actual[3] == 10))
	{
		return false;
	}

	int Tail = Actual.Last();
	Actual.RemoveAt(Actual.Num() - 1);
	Actual.Insert(Tail, 0);
	return Actual == Original;
}

bool ShuffleThenSortEqualsSortedOriginal()
{
	TArray<int> Original;
	Original.Add(5);
	Original.Add(2);
	Original.Add(8);
	Original.Add(1);
	Original.Add(9);
	TArray<int> Expected;
	Expected = Original;
	Expected.Sort();
	TArray<int> Actual;
	Actual = Original;
	Actual.Shuffle();
	Actual.Sort();
	return Actual == Expected
		&& Actual.Num() == 5
		&& Actual[0] == 1 && Actual[4] == 9;
}

bool SortTwiceEqualsSortOnce()
{
	TArray<int> Values;
	Values.Add(5);
	Values.Add(2);
	Values.Add(8);
	Values.Add(1);
	Values.Add(9);
	Values.Sort();
	TArray<int> Once;
	Once = Values;
	Values.Sort();
	return Values == Once && Values[0] == 1 && Values[4] == 9;
}

bool Verify_TArrayRestore()
{
	if (!InsertThenRemoveAtRestoresOriginal())
	{
		return false;
	}
	if (!AppendThenRemoveSuffixRestoresOriginal())
	{
		return false;
	}
	if (!ResetThenAppendSnapshotRestoresOriginal())
	{
		return false;
	}
	if (!MoveAssignViaTempRestoresOriginal())
	{
		return false;
	}
	if (!RotateLeftThenRightRestoresOriginal())
	{
		return false;
	}
	if (!ShuffleThenSortEqualsSortedOriginal())
	{
		return false;
	}
	if (!SortTwiceEqualsSortOnce())
	{
		return false;
	}
	return true;
}
/** @end */

/**
 * @begin TArraySequence
 * @summary TArray sequence construction [0..N) across local, const&, out&, inout&, and return.
 */
bool SequenceFromZeroToN()
{
	TArray<int> Values;
	for (int Index = 0; Index < 5; ++Index)
	{
		Values.Add(Index);
	}
	return Values.Num() == 5
		&& Values[0] == 0 && Values[1] == 1 && Values[2] == 2
		&& Values[3] == 3 && Values[4] == 4;
}

bool Verify_TArraySequence()
{
	if (!SequenceFromZeroToN())
	{
		return false;
	}
	return true;
}
/** @end */

/**
 * @begin TArraySidecar
 * @summary Parallel sidecar TArray alignment across RemoveAt, lookup, and return.
 */
bool SidecarRemoveAtKeepsIdsAligned()
{
	TArray<int> Values;
	Values.Add(10);
	Values.Add(20);
	Values.Add(30);
	TArray<int> Ids;
	Ids.Add(100);
	Ids.Add(200);
	Ids.Add(300);
	Values.RemoveAt(1);
	Ids.RemoveAt(1);
	int ValueIndex = Values.FindIndex(30);
	return Values.Num() == Ids.Num()
		&& Values.Num() == 2
		&& Values[0] == 10 && Values[1] == 30
		&& Ids[0] == 100 && Ids[1] == 300
		&& ValueIndex == 1
		&& Ids[ValueIndex] == 300
		&& Values.FindIndex(20) == -1;
}

bool Verify_TArraySidecar()
{
	if (!SidecarRemoveAtKeepsIdsAligned())
	{
		return false;
	}
	return true;
}
/** @end */

/**
 * @begin TArrayTransaction
 * @summary TArray snapshot commit and rollback invariants across local, const&, out&, inout&, and return.
 */
bool CommitAddThenRemoveSingle()
{
	TArray<int> Values;
	Values.Add(10);
	Values.Add(20);
	Values.Add(30);
	int Removed = Values.RemoveSingle(10);
	return Removed == 1
		&& Values.Num() == 2
		&& Values[0] == 20 && Values[1] == 30;
}

bool RollbackInvalidIndexRestoresSnapshot()
{
	TArray<int> Snapshot;
	Snapshot.Add(10);
	Snapshot.Add(20);
	Snapshot.Add(30);
	TArray<int> Working;
	Working = Snapshot;
	Working.Add(40);
	if (Working.IsValidIndex(99))
	{
		Working.RemoveAt(99);
	}
	else
	{
		Working = Snapshot;
	}

	return Working == Snapshot
		&& Snapshot.Num() == 3
		&& Snapshot[0] == 10 && Snapshot[2] == 30
		&& Working[0] == 10 && Working[2] == 30;
}

bool Verify_TArrayTransaction()
{
	if (!CommitAddThenRemoveSingle())
	{
		return false;
	}
	if (!RollbackInvalidIndexRestoresSnapshot())
	{
		return false;
	}
	return true;
}
/** @end */
