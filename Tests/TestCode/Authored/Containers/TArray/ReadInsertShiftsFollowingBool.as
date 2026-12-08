/**
 * @version v1
 * @summary A const& TArray<bool> reports Insert order.
 * @topic Containers
 *
 * ReadInsertShiftsFollowingBool
 */
/**
 * @begin ReadInsertShiftsFollowingBool
 * @summary A const& TArray<bool> reports Insert order.
 * @topic Containers
 */
bool ReadInsertShiftsFollowingBool(const TArray<bool>& Values)
{
	return Values.Num() == 4 && Values[0] == false && Values[1] == true && Values[2] == true && Values[3] == false;
}
/** @end */
