/**
 * @version v1
 * @summary An & TMap<int, int> doubles each value through range-for.
 * @topic Containers
 *
 * MutateForEachPair
 */
/**
 * @begin MutateForEachPair
 * @summary An & TMap<int, int> doubles each value through range-for.
 * @topic Containers
 */
void MutateForEachPair(TMap<int, int>& Values)
{
	for (auto& __Pair : Values)
	{
		int Key = __Pair.Key;
		int Value = __Pair.Value;
		Values[Key] = Value * 2;
	}
}
/** @end */
