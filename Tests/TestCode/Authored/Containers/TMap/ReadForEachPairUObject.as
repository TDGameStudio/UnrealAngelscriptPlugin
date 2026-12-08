/**
 * @version v1
 * @summary A const& TMap<int, UObject> is visited by range-for without writing the map back.
 * @topic Containers
 *
 * ReadForEachPairUObject
 */
/**
 * @begin ReadForEachPairUObject
 * @summary A const& TMap<int, UObject> is visited by range-for without writing the map back.
 * @topic Containers
 */
bool ReadForEachPairUObject(const TMap<int, UObject>& Values)
{
	int Count = 0;
	for (const auto& __Pair : Values)
	{
		int Key = __Pair.Key;
		const UObject Value = __Pair.Value;
		if (!Values.Contains(Key) || Values[Key] != Value || Value == nullptr)
		{
			return false;
		}
		Count += 1;
	}
	return Count == 3;
}
/** @end */
