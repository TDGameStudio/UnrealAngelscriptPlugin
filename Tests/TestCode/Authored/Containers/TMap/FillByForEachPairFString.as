/**
 * @version v1
 * @summary An & TMap<FString, int> is filled by range-for from a local source.
 * @topic Containers
 *
 * FillByForEachPairFString
 */
/**
 * @begin FillByForEachPairFString
 * @summary An & TMap<FString, int> is filled by range-for from a local source.
 * @topic Containers
 */
void FillByForEachPairFString(TMap<FString, int>& Result)
{
	TMap<FString, int> Source;
	Source.Add("alpha", 100);
	Source.Add("beta", 200);
	Source.Add("gamma", 300);
	for (auto& __Pair : Source)
	{
		FString Key = __Pair.Key;
		int Value = __Pair.Value;
		Result.Add(Key, Value);
	}
}
/** @end */
