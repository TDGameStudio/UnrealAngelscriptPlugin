/**
 * @version v1
 * @summary StaticJIT D7: TArray, TMap, TSet operations and iterators.
 * @topic StaticJIT
 *
 * D7_UEContainers // StaticJIT D7: TArray, TMap, TSet operations and iterators.
 */
/**
 * @begin D7_UEContainers
 * @summary StaticJIT D7: TArray, TMap, TSet operations and iterators.
 * @topic StaticJIT
 */
int32 D7_TArrayOperations(int32 Count)
{
	TArray<int32> Arr;
	for (int32 i = 0; i < Count; ++i)
	{
		Arr.Add((i + 1) * 3);
	}
	if (Arr.Num() >= 2)
	{
		Arr.RemoveAt(0);
		Arr.Insert(99, 1);
	}
	int32 Sum = 0;
	for (int32 Val : Arr)
	{
		Sum += Val;
	}
	bool bHas99 = Arr.Contains(99);
	int32 Idx = Arr.FindIndex(99);
	Arr.Empty();
	return Sum + (bHas99 ? 1000 : 0) + Idx * 10 + Arr.Num();
}

int32 D7_TMapOperations(int32 Multiplier)
{
	TMap<FString, int32> Map;
	Map.Add("alpha", 10 * Multiplier);
	Map.Add("beta", 20 * Multiplier);
	Map.Add("gamma", 30 * Multiplier);

	int32 BetaVal = 0;
	bool bFoundBeta = Map.Find("beta", BetaVal);
	bool bHasGamma = Map.Contains("gamma");
	Map.Remove("alpha");

	int32 IterSum = 0;
	for (auto Pair : Map)
	{
		IterSum += Pair.GetValue();
	}
	int32 Remaining = Map.Num();
	Map.Empty();
	return (bFoundBeta ? BetaVal : -1) + (bHasGamma ? 100 : 0) + IterSum + Remaining * 7 + Map.Num();
}

int32 D7_TSetOperations(int32 Base)
{
	TSet<int32> Set;
	Set.Add(Base);
	Set.Add(Base + 5);
	Set.Add(Base + 10);
	Set.Add(Base); // duplicate
	bool bHasMid = Set.Contains(Base + 5);
	Set.Remove(Base);
	int32 Sum = 0;
	for (int32 Elem : Set)
	{
		Sum += Elem;
	}
	return Sum + Set.Num() * 100 + (bHasMid ? 1 : 0);
}
/** @end */
