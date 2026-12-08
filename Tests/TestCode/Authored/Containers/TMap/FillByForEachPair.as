/**
 * @version v1
 * @summary An & TMap<int, int> is filled by range-for from a local source.
 * @topic Containers
 *
 * FillByForEachPair
 */
/**
 * @begin FillByForEachPair
 * @summary An & TMap<int, int> is filled by range-for from a local source.
 * @topic Containers
 */
void FillByForEachPair(TMap<int, int>& Result)
{
	TMap<int, int> Source;
	Source.Add(10, 100);
	Source.Add(20, 200);
	Source.Add(30, 300);
	for (auto& __Pair : Source)
	{
		int Key = __Pair.Key;
		int Value = __Pair.Value;
		Result.Add(Key, Value);
	}
}
/** @end */
