/**
 * @version v1
 * @summary A const& TMap<int, bool> reports GetValues membership without writing the map back.
 * @topic Containers
 *
 * ReadGetValuesListsStoredValuesBool
 */
/**
 * @begin ReadGetValuesListsStoredValuesBool
 * @summary A const& TMap<int, bool> reports GetValues membership without writing the map back.
 * @topic Containers
 */
bool ReadGetValuesListsStoredValuesBool(const TMap<int, bool>& Values)
{
	TArray<bool> OutValues;
	Values.GetValues(OutValues);
	return OutValues.Num() == 3 && OutValues.Contains(true) && OutValues.Contains(false);
}
/** @end */
