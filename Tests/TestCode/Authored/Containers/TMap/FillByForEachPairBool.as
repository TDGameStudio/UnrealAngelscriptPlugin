/**
 * @version v1
 * @summary An & TMap<int, bool> is filled by range-for from a local source.
 * @topic Containers
 *
 * FillByForEachPairBool
 */
/**
 * @begin FillByForEachPairBool
 * @summary An & TMap<int, bool> is filled by range-for from a local source.
 * @topic Containers
 */
void FillByForEachPairBool(TMap<int, bool>& Result)
{
	TMap<int, bool> Source;
	Source.Add(1, true);
	Source.Add(2, false);
	Source.Add(3, true);
	for (auto& __Pair : Source)
	{
		int Key = __Pair.Key;
		bool Value = __Pair.Value;
		Result.Add(Key, Value);
	}
}
/** @end */
