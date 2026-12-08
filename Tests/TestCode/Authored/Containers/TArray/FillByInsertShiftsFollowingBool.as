/**
 * @version v1
 * @summary An & TArray<bool> is filled by Insert at an index.
 * @topic Containers
 *
 * FillByInsertShiftsFollowingBool
 */
/**
 * @begin FillByInsertShiftsFollowingBool
 * @summary An & TArray<bool> is filled by Insert at an index.
 * @topic Containers
 */
void FillByInsertShiftsFollowingBool(TArray<bool>& Result)
{
	Result.Add(false);
	Result.Add(true);
	Result.Add(false);
	Result.Insert(true, 1);
}
/** @end */
