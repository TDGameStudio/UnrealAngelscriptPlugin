/**
 * @version v1
 * @summary A const& TMap<FString, int> is visited by range-for without writing the map back.
 * @topic Containers
 *
 * ReadForEachPairFString
 */
/**
 * @begin ReadForEachPairFString
 * @summary A const& TMap<FString, int> is visited by range-for without writing the map back.
 * @topic Containers
 */
bool ReadForEachPairFString(const TMap<FString, int>& Values)
{
	int Count = 0;
	int Sum = 0;
	for (const auto& __Pair : Values)
	{
		FString Key = __Pair.Key;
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
