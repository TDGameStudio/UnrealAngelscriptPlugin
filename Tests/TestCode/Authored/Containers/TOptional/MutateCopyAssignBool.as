/**
 * @version v1
 * @summary An & TOptional<bool> is overwritten by copy assignment.
 * @topic Containers
 *
 * MutateCopyAssignBool
 */
/**
 * @begin MutateCopyAssignBool
 * @summary An & TOptional<bool> is overwritten by copy assignment.
 * @topic Containers
 */
void MutateCopyAssignBool(TOptional<bool>& Value)
{
	TOptional<bool> Other;
	Other.Set(false);
	Value = Other;
}
/** @end */
