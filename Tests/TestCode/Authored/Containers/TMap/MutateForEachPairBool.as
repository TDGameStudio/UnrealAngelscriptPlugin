/**
 * @version v1
 * @summary An & TMap<int, bool> flips each value through range-for.
 * @topic Containers
 *
 * MutateForEachPairBool
 */
/**
 * @begin MutateForEachPairBool
 * @summary An & TMap<int, bool> flips each value through range-for.
 * @topic Containers
 */
void MutateForEachPairBool(TMap<int, bool>& Values)
{
	for (auto& __Pair : Values)
	{
		int Key = __Pair.Key;
		bool Value = __Pair.Value;
		Values[Key] = !Value;
	}
}
/** @end */
