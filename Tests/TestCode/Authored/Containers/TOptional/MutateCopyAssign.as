/**
 * @version v1
 * @summary An & TOptional<int32> is overwritten by copy assignment.
 * @topic Containers
 *
 * MutateCopyAssign
 */
/**
 * @begin MutateCopyAssign
 * @summary An & TOptional<int32> is overwritten by copy assignment.
 * @topic Containers
 */
void MutateCopyAssign(TOptional<int32>& Value)
{
	TOptional<int32> Other;
	Other.Set(11);
	Value = Other;
}
/** @end */
