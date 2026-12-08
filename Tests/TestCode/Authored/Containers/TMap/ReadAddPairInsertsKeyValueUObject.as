/**
 * @version v1
 * @summary A const& TMap<int, UObject> reports Add pairs without writing the map back.
 * @topic Containers
 *
 * ReadAddPairInsertsKeyValueUObject
 */
/**
 * @begin ReadAddPairInsertsKeyValueUObject
 * @summary A const& TMap<int, UObject> reports Add pairs without writing the map back.
 * @topic Containers
 */
bool ReadAddPairInsertsKeyValueUObject(const TMap<int, UObject>& Values)
{
	return Values.Num() == 3
		&& Values.Contains(10) && Values.Contains(20) && Values.Contains(30)
		&& Values[10] != nullptr && Values[20] != nullptr && Values[30] != nullptr;
}
/** @end */
