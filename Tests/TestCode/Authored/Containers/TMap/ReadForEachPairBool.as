/**
 * @version v1
 * @summary A const& TMap<int, bool> is visited by range-for without writing the map back.
 * @topic Containers
 *
 * ReadForEachPairBool
 */
/**
 * @begin ReadForEachPairBool
 * @summary A const& TMap<int, bool> is visited by range-for without writing the map back.
 * @topic Containers
 */
bool ReadForEachPairBool(const TMap<int, bool>& Values)
{
	int Count = 0;
	for (const auto& __Pair : Values)
	{
		int Key = __Pair.Key;
		bool Value = __Pair.Value;
		if (!Values.Contains(Key) || Values[Key] != Value)
		{
			return false;
		}
		Count += 1;
	}
	return Count == 3;
}
/** @end */
