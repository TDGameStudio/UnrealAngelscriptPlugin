/**
 * @version v1
 * @summary A const& TMap<int, FVector> is visited by range-for without writing the map back.
 * @topic Containers
 *
 * ReadForEachPairFVector
 */
/**
 * @begin ReadForEachPairFVector
 * @summary A const& TMap<int, FVector> is visited by range-for without writing the map back.
 * @topic Containers
 */
bool ReadForEachPairFVector(const TMap<int, FVector>& Values)
{
	int Count = 0;
	for (const auto& __Pair : Values)
	{
		int Key = __Pair.Key;
		FVector Value = __Pair.Value;
		if (!Values.Contains(Key) || !Values[Key].Equals(Value))
		{
			return false;
		}
		Count += 1;
	}
	return Count == 3;
}
/** @end */
