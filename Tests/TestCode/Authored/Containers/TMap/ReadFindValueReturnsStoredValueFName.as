/**
 * @version v1
 * @summary A const& TMap<FName, int> reports Find of a present key without writing the map back.
 * @topic Containers
 *
 * ReadFindValueReturnsStoredValueFName
 */
/**
 * @begin ReadFindValueReturnsStoredValueFName
 * @summary A const& TMap<FName, int> reports Find of a present key without writing the map back.
 * @topic Containers
 */
bool ReadFindValueReturnsStoredValueFName(const TMap<FName, int>& Values)
{
	int Found = 0;
	return Values.Find(FName("Red"), Found) && Found == 1 && !Values.Find(FName("Missing"), Found);
}
/** @end */
