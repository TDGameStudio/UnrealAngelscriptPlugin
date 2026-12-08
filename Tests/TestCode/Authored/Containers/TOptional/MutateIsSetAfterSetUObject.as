/**
 * @version v1
 * @summary An & TOptional<UObject> is unset by Reset.
 * @topic Containers
 *
 * MutateIsSetAfterSetUObject
 */
/**
 * @begin MutateIsSetAfterSetUObject
 * @summary An & TOptional<UObject> is unset by Reset.
 * @topic Containers
 */
void MutateIsSetAfterSetUObject(TOptional<UObject>& Value)
{
	Value.Reset();
}
/** @end */
