/**
 * @version v1
 * @summary An & TOptional<FName> is overwritten by copy assignment.
 * @topic Containers
 *
 * MutateCopyAssignFName
 */
/**
 * @begin MutateCopyAssignFName
 * @summary An & TOptional<FName> is overwritten by copy assignment.
 * @topic Containers
 */
void MutateCopyAssignFName(TOptional<FName>& Value)
{
	TOptional<FName> Other;
	Other.Set(FName("Green"));
	Value = Other;
}
/** @end */
