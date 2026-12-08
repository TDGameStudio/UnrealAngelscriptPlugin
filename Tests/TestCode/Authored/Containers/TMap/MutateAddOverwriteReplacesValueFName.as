/**
 * @version v1
 * @summary An & TMap<FName, int> overwrites an existing key by Add.
 * @topic Containers
 *
 * MutateAddOverwriteReplacesValueFName
 */
/**
 * @begin MutateAddOverwriteReplacesValueFName
 * @summary An & TMap<FName, int> overwrites an existing key by Add.
 * @topic Containers
 */
void MutateAddOverwriteReplacesValueFName(TMap<FName, int>& Values)
{
	Values.Add(FName("Red"), 9);
}
/** @end */
