/**
 * @version v1
 * @summary An & TOptional<FString> is overwritten by copy assignment.
 * @topic Containers
 *
 * MutateCopyAssignFString
 */
/**
 * @begin MutateCopyAssignFString
 * @summary An & TOptional<FString> is overwritten by copy assignment.
 * @topic Containers
 */
void MutateCopyAssignFString(TOptional<FString>& Value)
{
	TOptional<FString> Other;
	Other.Set("beta");
	Value = Other;
}
/** @end */
