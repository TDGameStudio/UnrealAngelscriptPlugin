/**
 * @version v1
 * @summary An & TMap<FName, int> doubles each value through range-for.
 * @topic Containers
 *
 * MutateForEachPairFName
 */
/**
 * @begin MutateForEachPairFName
 * @summary An & TMap<FName, int> doubles each value through range-for.
 * @topic Containers
 */
void MutateForEachPairFName(TMap<FName, int>& Values)
{
	for (auto& __Pair : Values)
	{
		FName Key = __Pair.Key;
		int Value = __Pair.Value;
		Values[Key] = Value * 2;
	}
}
/** @end */
