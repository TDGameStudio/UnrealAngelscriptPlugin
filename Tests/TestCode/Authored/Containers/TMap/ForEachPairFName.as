/**
 * @version v1
 * @summary Value and key-value for-range visit every FName-key pair.
 * @topic Containers
 *
 * ForEachPairFName
 */
/**
 * @begin ForEachPairFName
 * @summary Value and key-value for-range visit every FName-key pair.
 * @topic Containers
 */
bool ForEachPairFName()
{
	TMap<FName, int> Map;
	Map.Add(FName("Red"), 1);
	Map.Add(FName("Green"), 2);
	int ValueSum = 0;
	for (int Value : Map)
	{
		ValueSum += Value;
	}
	int PairCount = 0;
	int PairSum = 0;
	for (auto& __Pair : Map)
	{
		FName Key = __Pair.Key;
		int Value = __Pair.Value;
		PairCount += 1;
		PairSum += Value;
		if (Key != FName("Red") && Key != FName("Green"))
		{
			PairCount = -1;
		}
	}
	return ValueSum == 3 && PairCount == 2 && PairSum == 3;
}
/** @end */
