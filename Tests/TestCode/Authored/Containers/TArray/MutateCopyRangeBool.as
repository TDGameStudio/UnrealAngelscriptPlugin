/**
 * @version v1
 * @summary An & TArray<bool> is overwritten in place by Copy.
 * @topic Containers
 *
 * MutateCopyRangeBool
 */
/**
 * @begin MutateCopyRangeBool
 * @summary An & TArray<bool> is overwritten in place by Copy.
 * @topic Containers
 */
void MutateCopyRangeBool(TArray<bool>& Values)
{
	TArray<bool> Source;
	Source.Add(true);
	Source.Add(false);
	Values.Copy(Source, 0, 2, 0);
}
/** @end */
