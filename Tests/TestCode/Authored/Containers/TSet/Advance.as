/**
 * @summary Pure composite TSet invariant scenarios (10 scenarios across 6 suites, JIT-eligible).
 * @topic Containers, TSet, GameTest, Advance, JIT
 */

/**
 * @begin TSetCompose
 * @summary Composite TSet operations: copied value Add and foreach membership count.
 */
bool AddCopiedValueAsNewMember()
{
	TSet<int> Values;
	Values.Add(10);
	Values.Add(20);
	int Copied = 0;
	for (int Item : Values)
	{
		if (Item == 10)
		{
			Copied = Item;
		}
	}
	Values.Add(Copied + 20);
	return Values.Num() == 3
		&& Values.Contains(10) && Values.Contains(20) && Values.Contains(30);
}

bool ForEachCountMatchesNum()
{
	TSet<int> Values;
	Values.Add(10);
	Values.Add(20);
	Values.Add(30);
	int Count = 0;
	for (int Item : Values)
	{
		if (!Values.Contains(Item))
		{
			return false;
		}
		Count++;
	}
	return Count == 3 && Values.Num() == 3;
}

bool Verify_TSetCompose()
{
	if (!AddCopiedValueAsNewMember())
	{
		return false;
	}
	if (!ForEachCountMatchesNum())
	{
		return false;
	}
	return true;
}
/** @end */

/**
 * @begin TSetReplay
 * @summary Deterministic TSet operation log replay against hand-written expected membership.
 */
bool ReplayFixedOpLog()
{
	TSet<int> Values;
	Values.Add(7);
	Values.Add(3);
	Values.Add(7);
	Values.Remove(3);
	Values.Empty();
	Values.Add(1);
	Values.Add(2);
	return Values.Num() == 2 && Values.Contains(1) && Values.Contains(2);
}

bool Verify_TSetReplay()
{
	if (!ReplayFixedOpLog())
	{
		return false;
	}
	return true;
}
/** @end */

/**
 * @begin TSetRestore
 * @summary TSet inverse-operation and snapshot restoration invariants (Add/Remove, Remove/Add, Empty/Assign).
 */
bool AddThenRemoveRestoresOriginal()
{
	TSet<int> Original;
	Original.Add(10);
	Original.Add(20);
	TSet<int> Actual;
	Actual = Original;
	Actual.Add(30);
	if (Actual.Num() != 3 || !Actual.Contains(30))
	{
		return false;
	}

	Actual.Remove(30);
	return Actual == Original;
}

bool RemoveThenAddRestoresOriginal()
{
	TSet<int> Original;
	Original.Add(10);
	Original.Add(20);
	TSet<int> Actual;
	Actual = Original;
	Actual.Remove(20);
	if (Actual.Contains(20) || Actual.Num() != 1)
	{
		return false;
	}

	Actual.Add(20);
	return Actual == Original && Actual.Num() == 2;
}

bool EmptyThenAssignSnapshotRestoresOriginal()
{
	TSet<int> Original;
	Original.Add(10);
	Original.Add(20);
	TSet<int> Actual;
	Actual = Original;
	Actual.Empty();
	if (Actual.Num() != 0)
	{
		return false;
	}

	Actual = Original;
	return Actual == Original;
}

bool Verify_TSetRestore()
{
	if (!AddThenRemoveRestoresOriginal())
	{
		return false;
	}
	if (!RemoveThenAddRestoresOriginal())
	{
		return false;
	}
	if (!EmptyThenAssignSnapshotRestoresOriginal())
	{
		return false;
	}
	return true;
}
/** @end */

/**
 * @begin TSetSequence
 * @summary TSet membership sequence construction [0..N).
 */
bool SequenceFromZeroToN()
{
	TSet<int> Values;
	for (int Index = 0; Index < 5; ++Index)
	{
		Values.Add(Index);
	}
	return Values.Num() == 5
		&& Values.Contains(0) && Values.Contains(4)
		&& !Values.Contains(5);
}

bool Verify_TSetSequence()
{
	if (!SequenceFromZeroToN())
	{
		return false;
	}
	return true;
}
/** @end */

/**
 * @begin TSetSidecar
 * @summary Parallel TSet and TArray sidecar alignment under Remove.
 */
bool SidecarRemoveKeepsIdsAligned()
{
	TSet<int> Values;
	Values.Add(10);
	Values.Add(20);
	Values.Add(30);
	TArray<int> Ids;
	Ids.Add(10);
	Ids.Add(20);
	Ids.Add(30);
	Values.Remove(20);
	Ids.Remove(20);
	return Values.Num() == Ids.Num()
		&& Values.Num() == 2
		&& Values.Contains(10) && Values.Contains(30)
		&& !Values.Contains(20)
		&& Ids.Contains(10) && Ids.Contains(30)
		&& !Ids.Contains(20);
}

bool Verify_TSetSidecar()
{
	if (!SidecarRemoveKeepsIdsAligned())
	{
		return false;
	}
	return true;
}
/** @end */

/**
 * @begin TSetTransaction
 * @summary TSet snapshot commit and rollback invariants using Contains as guard.
 */
bool CommitAddThenRemove()
{
	TSet<int> Values;
	Values.Add(10);
	Values.Add(20);
	Values.Add(30);
	bool Removed = Values.Remove(10);
	return Removed
		&& Values.Num() == 2
		&& Values.Contains(20) && Values.Contains(30)
		&& !Values.Contains(10);
}

bool RollbackMissingMemberRestoresSnapshot()
{
	TSet<int> Snapshot;
	Snapshot.Add(10);
	Snapshot.Add(20);
	TSet<int> Working;
	Working = Snapshot;
	Working.Add(30);
	if (Working.Contains(99))
	{
		Working.Remove(99);
	}
	else
	{
		Working = Snapshot;
	}

	return Working == Snapshot
		&& Snapshot.Num() == 2
		&& Snapshot.Contains(10) && Snapshot.Contains(20);
}

bool Verify_TSetTransaction()
{
	if (!CommitAddThenRemove())
	{
		return false;
	}
	if (!RollbackMissingMemberRestoresSnapshot())
	{
		return false;
	}
	return true;
}
/** @end */
