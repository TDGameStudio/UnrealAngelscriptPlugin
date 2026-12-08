/**
 * @version v1
 * @summary An & TArray<float> receives AddUnique of a new value and a duplicate.
 * @topic Containers
 *
 * MutateAddUniqueRejectsDuplicateFloat
 */
/**
 * @begin MutateAddUniqueRejectsDuplicateFloat
 * @summary An & TArray<float> receives AddUnique of a new value and a duplicate.
 * @topic Containers
 */
void MutateAddUniqueRejectsDuplicateFloat(TArray<float>& Values)
{
	Values.AddUnique(30.0f);
	Values.AddUnique(20.0f);
}
/** @end */
