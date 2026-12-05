/**
 * @version v1
 * @summary Benchmark 4: TArray<int32> Reserve/Add/Index + TMap<int32,int32> Contains/Num.
 * @topic Performance
 *
 * Containers // Benchmark 4: TArray<int32> Reserve/Add/Index + TMap<int32,int32> Contains/Num.
 */
/**
 * @begin Containers
 * @summary Benchmark 4: TArray<int32> Reserve/Add/Index + TMap<int32,int32> Contains/Num.
 * @topic Performance
 */
int32 Perf_ArrayAndMap(int32 N)
{
	TArray<int32> Arr;
	Arr.Reserve(N);
	for (int32 i = 0; i < N; ++i)
	{
		Arr.Add((i * 7 + 3) & 1023);
	}
	int32 Sum = 0;
	for (int32 i = 0; i < Arr.Num(); ++i)
	{
		Sum += Arr[i];
	}
	TMap<int32, int32> Map;
	int32 MapLimit = N / 4;
	for (int32 i = 0; i < MapLimit; ++i)
	{
		Map.Add(i, i * 3);
	}
	int32 Hits = 0;
	for (int32 i = 0; i < MapLimit; ++i)
	{
		if (Map.Contains(i))
		{
			++Hits;
		}
	}
	return Sum + Hits + Map.Num();
}
/** @end */
