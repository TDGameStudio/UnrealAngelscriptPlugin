/**
 * @version v1
 * @summary An & TOptional<FName> is overwritten by Set.
 * @topic Containers
 *
 * MutateSetValueFName
 */
/**
 * @begin MutateSetValueFName
 * @summary An & TOptional<FName> is overwritten by Set.
 * @topic Containers
 */
void MutateSetValueFName(TOptional<FName>& Value)
{
	Value.Set(FName("Green"));
}
/** @end */
