/**
 * @version v1
 * @summary An & TArray<bool> is filled then Remove deletes every match.
 * @topic Containers
 *
 * FillByRemoveAllMatchesBool
 */
/**
 * @begin FillByRemoveAllMatchesBool
 * @summary An & TArray<bool> is filled then Remove deletes every match.
 * @topic Containers
 */
void FillByRemoveAllMatchesBool(TArray<bool>& Result)
{
	Result.Add(true);
	Result.Add(false);
	Result.Add(true);
	Result.Add(false);
	Result.Add(true);
	Result.Remove(true);
}
/** @end */
