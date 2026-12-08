/**
 * @version v1
 * @summary A const& TMap<FName, int> reports Add pairs without writing the map back.
 * @topic Containers
 *
 * ReadAddPairInsertsKeyValueFName
 */
/**
 * @begin ReadAddPairInsertsKeyValueFName
 * @summary A const& TMap<FName, int> reports Add pairs without writing the map back.
 * @topic Containers
 */
bool ReadAddPairInsertsKeyValueFName(const TMap<FName, int>& Values)
{
	return Values.Num() == 3
		&& Values.Contains(FName("Red")) && Values.Contains(FName("Green")) && Values.Contains(FName("Blue"))
		&& Values[FName("Red")] == 1
		&& Values[FName("Green")] == 2
		&& Values[FName("Blue")] == 3;
}
/** @end */
