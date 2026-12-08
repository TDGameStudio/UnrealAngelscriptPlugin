/**
 * @version v1
 * @summary An & TMap<int, FVector> scales each value through range-for.
 * @topic Containers
 *
 * MutateForEachPairFVector
 */
/**
 * @begin MutateForEachPairFVector
 * @summary An & TMap<int, FVector> scales each value through range-for.
 * @topic Containers
 */
void MutateForEachPairFVector(TMap<int, FVector>& Values)
{
	for (auto& __Pair : Values)
	{
		int Key = __Pair.Key;
		FVector Value = __Pair.Value;
		Values[Key] = Value * 2.0f;
	}
}
/** @end */
