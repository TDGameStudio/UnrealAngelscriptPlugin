/**
 * @summary Pure composite TMap invariant scenarios (10 scenarios across 6 suites, JIT-eligible).
 * @topic Containers, TMap, GameHost, Advance, JIT
 */

/**
 * @begin TMapCompose
 * @summary Composite TMap operations: copied value Add under new key and in-place foreach SetValue mutation.
 */
bool AddCopiedValueUnderNewKey()
{
	TMap<int, int> Values;
	Values.Add(10, 100);
	Values.Add(20, 200);
	int Copied = Values[10];
	Values.Add(30, Copied);
	return Values.Num() == 3
		&& Values[10] == 100 && Values[20] == 200 && Values[30] == 100;
}

bool ForEachSetValueDoubles()
{
	TMap<int, int> Values;
	Values.Add(10, 100);
	Values.Add(20, 200);
	Values.Add(30, 300);
	int Count = 0;
	for (auto& Element : Values)
	{
		Count++;
		Element.Value = Element.Value * 2;
	}
	return Count == 3
		&& Values[10] == 200 && Values[20] == 400 && Values[30] == 600;
}

bool Verify_TMapCompose()
{
	if (!AddCopiedValueUnderNewKey())
	{
		return false;
	}
	if (!ForEachSetValueDoubles())
	{
		return false;
	}
	return true;
}
/** @end */

/**
 * @begin TMapReplay
 * @summary Deterministic TMap operation log replay with Add, overwrite, Remove, Empty, and FindOrAdd.
 */
bool ReplayFixedOpLog()
{
	TMap<int, int> Values;
	Values.Add(7, 70);
	Values.Add(3, 30);
	Values.Add(7, 71);
	Values.Remove(3);
	Values.Empty();
	Values.FindOrAdd(1) = 10;
	Values.FindOrAdd(2) = 20;
	return Values.Num() == 2 && Values[1] == 10 && Values[2] == 20;
}

bool Verify_TMapReplay()
{
	if (!ReplayFixedOpLog())
	{
		return false;
	}
	return true;
}
/** @end */

/**
 * @begin TMapRestore
 * @summary TMap inverse-operation and snapshot restoration invariants (Add/Remove, overwrite/restore, Empty/assign).
 */
bool AddThenRemoveRestoresOriginal()
{
	TMap<int, int> Original;
	Original.Add(10, 100);
	Original.Add(20, 200);
	TMap<int, int> Actual;
	Actual = Original;
	Actual.Add(30, 300);
	if (Actual.Num() != 3 || Actual[30] != 300)
	{
		return false;
	}

	Actual.Remove(30);
	return Actual == Original;
}

bool OverwriteThenRestoreValue()
{
	TMap<int, int> Original;
	Original.Add(10, 100);
	TMap<int, int> Actual;
	Actual = Original;
	Actual.Add(10, 999);
	if (Actual[10] != 999)
	{
		return false;
	}

	Actual.Add(10, 100);
	return Actual == Original && Actual.Num() == 1;
}

bool EmptyThenAssignSnapshotRestoresOriginal()
{
	TMap<int, int> Original;
	Original.Add(10, 100);
	Original.Add(20, 200);
	TMap<int, int> Actual;
	Actual = Original;
	Actual.Empty();
	if (Actual.Num() != 0)
	{
		return false;
	}

	Actual = Original;
	return Actual == Original;
}

bool Verify_TMapRestore()
{
	if (!AddThenRemoveRestoresOriginal())
	{
		return false;
	}
	if (!OverwriteThenRestoreValue())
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
 * @begin TMapSequence
 * @summary TMap contiguous key/value sequence construction [0..N).
 */
bool SequenceFromZeroToN()
{
	TMap<int, int> Values;
	for (int Index = 0; Index < 5; ++Index)
	{
		Values.Add(Index, Index);
	}
	return Values.Num() == 5
		&& Values.Contains(0) && Values[0] == 0
		&& Values.Contains(4) && Values[4] == 4
		&& !Values.Contains(5);
}

bool Verify_TMapSequence()
{
	if (!SequenceFromZeroToN())
	{
		return false;
	}
	return true;
}
/** @end */

/**
 * @begin TMapSidecar
 * @summary Parallel sidecar TMap and TArray key alignment across Remove and lookup.
 */
bool SidecarRemoveKeepsIdsAligned()
{
	TMap<int, int> Values;
	Values.Add(10, 100);
	Values.Add(20, 200);
	Values.Add(30, 300);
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
		&& !Ids.Contains(20)
		&& Values[30] == 300;
}

bool Verify_TMapSidecar()
{
	if (!SidecarRemoveKeepsIdsAligned())
	{
		return false;
	}
	return true;
}
/** @end */

/**
 * @begin TMapTransaction
 * @summary TMap snapshot commit and rollback invariants guarded by Contains.
 */
bool CommitAddThenRemove()
{
	TMap<int, int> Values;
	Values.Add(10, 100);
	Values.Add(20, 200);
	Values.Add(30, 300);
	bool Removed = Values.Remove(10);
	return Removed
		&& Values.Num() == 2
		&& Values.Contains(20) && Values[20] == 200
		&& Values.Contains(30) && Values[30] == 300
		&& !Values.Contains(10);
}

bool RollbackMissingKeyRestoresSnapshot()
{
	TMap<int, int> Snapshot;
	Snapshot.Add(10, 100);
	Snapshot.Add(20, 200);
	TMap<int, int> Working;
	Working = Snapshot;
	Working.Add(30, 300);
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
		&& Snapshot[10] == 100 && Snapshot[20] == 200;
}

bool Verify_TMapTransaction()
{
	if (!CommitAddThenRemove())
	{
		return false;
	}
	if (!RollbackMissingKeyRestoresSnapshot())
	{
		return false;
	}
	return true;
}
/** @end */
