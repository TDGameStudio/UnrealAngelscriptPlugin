/**
 * @version v1
 * @summary An & TMap<FName, int> is replaced by assigning a new map.
 * @topic Containers
 *
 * MutateCopyAssignFName
 */
/**
 * @begin MutateCopyAssignFName
 * @summary An & TMap<FName, int> is replaced by assigning a new map.
 * @topic Containers
 */
void MutateCopyAssignFName(TMap<FName, int>& Values)
{
	TMap<FName, int> Source;
	Source.Add(FName("Red"), 1);
	Source.Add(FName("Green"), 2);
	Source.Add(FName("Blue"), 3);
	Values = Source;
}
/** @end */
