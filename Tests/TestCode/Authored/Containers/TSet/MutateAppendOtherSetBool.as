/**
 * @version v1
 * @summary An & TSet<bool> receives Append of another set.
 * @topic Containers
 *
 * MutateAppendOtherSetBool
 */
/**
 * @begin MutateAppendOtherSetBool
 * @summary An & TSet<bool> receives Append of another set.
 * @topic Containers
 */
void MutateAppendOtherSetBool(TSet<bool>& Values)
{
	TSet<bool> Other;
	Other.Add(false);
	Values.Append(Other);
}
/** @end */
