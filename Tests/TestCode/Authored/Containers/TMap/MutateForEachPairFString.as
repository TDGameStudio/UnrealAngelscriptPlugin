/**
 * @version v1
 * @summary An & TMap<FString, int> doubles each value through range-for.
 * @topic Containers
 *
 * MutateForEachPairFString
 */
/**
 * @begin MutateForEachPairFString
 * @summary An & TMap<FString, int> doubles each value through range-for.
 * @topic Containers
 */
void MutateForEachPairFString(TMap<FString, int>& Values)
{
	for (auto& __Pair : Values)
	{
		FString Key = __Pair.Key;
		int Value = __Pair.Value;
		Values[Key] = Value * 2;
	}
}
/** @end */
