/**
 * @version v1
 * @summary A const& TMap<int, int> is visited by range-for without writing the map back.
 * @topic Containers
 *
 * ReadForEachPair
 */
/**
 * @begin ReadForEachPair
 * @summary A const& TMap<int, int> is visited by range-for without writing the map back.
 * @topic Containers
 */
bool ReadForEachPair(const TMap<int, int>& Values)
{
	int Count = 0;
	int Sum = 0;
	for (const auto& __Pair : Values)
	{
		int Key = __Pair.Key;
		int Value = __Pair.Value;
		if (!Values.Contains(Key) || Values[Key] != Value)
		{
			return false;
		}
		Count += 1;
		Sum += Value;
	}
	return Count == 3 && Sum == 600;
}
/** @end */
