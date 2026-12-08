/**
 * @version v1
 * @summary An & TSet<FString> is replaced by assigning a new set.
 * @topic Containers
 *
 * MutateCopyAssignFString
 */
/**
 * @begin MutateCopyAssignFString
 * @summary An & TSet<FString> is replaced by assigning a new set.
 * @topic Containers
 */
void MutateCopyAssignFString(TSet<FString>& Values)
{
	TSet<FString> Source;
	Source.Add("alpha");
	Source.Add("beta");
	Values = Source;
}
/** @end */
