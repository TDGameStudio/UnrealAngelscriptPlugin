/**
 * @version v1
 * @summary An & TMap<int, FVector> is filled by range-for from a local source.
 * @topic Containers
 *
 * FillByForEachPairFVector
 */
/**
 * @begin FillByForEachPairFVector
 * @summary An & TMap<int, FVector> is filled by range-for from a local source.
 * @topic Containers
 */
void FillByForEachPairFVector(TMap<int, FVector>& Result)
{
	TMap<int, FVector> Source;
	Source.Add(1, FVector(1.0f, 0.0f, 0.0f));
	Source.Add(2, FVector(0.0f, 1.0f, 0.0f));
	Source.Add(3, FVector(0.0f, 0.0f, 1.0f));
	for (auto& __Pair : Source)
	{
		int Key = __Pair.Key;
		FVector Value = __Pair.Value;
		Result.Add(Key, Value);
	}
}
/** @end */
