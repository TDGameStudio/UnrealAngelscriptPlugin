/**
 * @version v1
 * @summary An & TArray<FRotator> keeps existing slots and Add appends (10,20,30).
 * @topic Containers
 *
 * MutateFRotatorArray
 */
/**
 * @begin MutateFRotatorArray
 * @summary An & TArray<FRotator> keeps existing slots and Add appends (10,20,30).
 * @topic Containers
 */
void MutateFRotatorArray(TArray<FRotator>& Values)
{
	Values.Add(FRotator(10.0f, 20.0f, 30.0f));
}
/** @end */
