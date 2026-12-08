/**
 * @version v1
 * @summary An & TSet<bool> is filled by Append of another set.
 * @topic Containers
 *
 * FillByAppendOtherSetBool
 */
/**
 * @begin FillByAppendOtherSetBool
 * @summary An & TSet<bool> is filled by Append of another set.
 * @topic Containers
 */
void FillByAppendOtherSetBool(TSet<bool>& Result)
{
	Result.Add(true);
	TSet<bool> Other;
	Other.Add(false);
	Result.Append(Other);
}
/** @end */
