/**
 * @version v1
 * @summary An & TArray<bool> is inverted in place by range-for ref.
 * @topic Containers
 *
 * MutateForEachElementBool
 */
/**
 * @begin MutateForEachElementBool
 * @summary An & TArray<bool> is inverted in place by range-for ref.
 * @topic Containers
 */
void MutateForEachElementBool(TArray<bool>& Values)
{
	for (bool& Value : Values)
	{
		Value = !Value;
	}
}
/** @end */
