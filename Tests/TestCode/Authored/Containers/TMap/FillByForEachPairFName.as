/**
 * @version v1
 * @summary An & TMap<FName, int> is filled by range-for from a local source.
 * @topic Containers
 *
 * FillByForEachPairFName
 */
/**
 * @begin FillByForEachPairFName
 * @summary An & TMap<FName, int> is filled by range-for from a local source.
 * @topic Containers
 */
void FillByForEachPairFName(TMap<FName, int>& Result)
{
	TMap<FName, int> Source;
	Source.Add(FName("Red"), 1);
	Source.Add(FName("Green"), 2);
	Source.Add(FName("Blue"), 3);
	for (auto& __Pair : Source)
	{
		FName Key = __Pair.Key;
		int Value = __Pair.Value;
		Result.Add(Key, Value);
	}
}
/** @end */
