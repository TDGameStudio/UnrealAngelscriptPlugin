/**
 * @version v1
 * @summary A const& TMap<int, bool> reports Add pairs without writing the map back.
 * @topic Containers
 *
 * ReadAddPairInsertsKeyValueBool
 */
/**
 * @begin ReadAddPairInsertsKeyValueBool
 * @summary A const& TMap<int, bool> reports Add pairs without writing the map back.
 * @topic Containers
 */
bool ReadAddPairInsertsKeyValueBool(const TMap<int, bool>& Values)
{
	return Values.Num() == 3
		&& Values.Contains(1) && Values.Contains(2) && Values.Contains(3)
		&& Values[1] == true
		&& Values[2] == false
		&& Values[3] == true;
}
/** @end */
