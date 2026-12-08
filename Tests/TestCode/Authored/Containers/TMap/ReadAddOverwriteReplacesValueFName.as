/**
 * @version v1
 * @summary A const& TMap<FName, int> reports the overwritten Add value.
 * @topic Containers
 *
 * ReadAddOverwriteReplacesValueFName
 */
/**
 * @begin ReadAddOverwriteReplacesValueFName
 * @summary A const& TMap<FName, int> reports the overwritten Add value.
 * @topic Containers
 */
bool ReadAddOverwriteReplacesValueFName(const TMap<FName, int>& Values)
{
	return Values.Num() == 1 && Values.Contains(FName("Red")) && Values[FName("Red")] == 9;
}
/** @end */
