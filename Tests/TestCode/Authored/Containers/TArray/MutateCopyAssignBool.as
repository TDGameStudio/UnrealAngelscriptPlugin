/**
 * @version v1
 * @summary An & TArray<bool> is replaced by assigning a new sequence.
 * @topic Containers
 *
 * MutateCopyAssignBool
 */
/**
 * @begin MutateCopyAssignBool
 * @summary An & TArray<bool> is replaced by assigning a new sequence.
 * @topic Containers
 */
void MutateCopyAssignBool(TArray<bool>& Values)
{
	TArray<bool> Source;
	Source.Add(false);
	Source.Add(true);
	Values = Source;
}
/** @end */
