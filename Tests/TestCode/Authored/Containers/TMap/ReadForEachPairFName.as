/**
 * @version v1
 * @summary A const& TMap<FName, int> is visited by range-for without writing the map back.
 * @topic Containers
 *
 * ReadForEachPairFName
 */
/**
 * @begin ReadForEachPairFName
 * @summary A const& TMap<FName, int> is visited by range-for without writing the map back.
 * @topic Containers
 */
bool ReadForEachPairFName(const TMap<FName, int>& Values)
{
	int Count = 0;
	int Sum = 0;
	for (const auto& __Pair : Values)
	{
		FName Key = __Pair.Key;
		int Value = __Pair.Value;
		if (!Values.Contains(Key) || Values[Key] != Value)
		{
			return false;
		}
		Count += 1;
		Sum += Value;
	}
	return Count == 3 && Sum == 6;
}
/** @end */
