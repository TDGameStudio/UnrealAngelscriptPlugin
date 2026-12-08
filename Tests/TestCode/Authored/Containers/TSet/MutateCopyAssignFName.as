/**
 * @version v1
 * @summary An & TSet<FName> is replaced by assigning a new set.
 * @topic Containers
 *
 * MutateCopyAssignFName
 */
/**
 * @begin MutateCopyAssignFName
 * @summary An & TSet<FName> is replaced by assigning a new set.
 * @topic Containers
 */
void MutateCopyAssignFName(TSet<FName>& Values)
{
	TSet<FName> Source;
	Source.Add(FName("Red"));
	Source.Add(FName("Green"));
	Values = Source;
}
/** @end */
