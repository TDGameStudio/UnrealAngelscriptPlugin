/**
 * @version v1
 * @summary An & TOptional<UObject> is unset by Reset.
 * @topic Containers
 *
 * MutateResetClearsUObject
 */
/**
 * @begin MutateResetClearsUObject
 * @summary An & TOptional<UObject> is unset by Reset.
 * @topic Containers
 */
void MutateResetClearsUObject(TOptional<UObject>& Value)
{
	Value.Reset();
}
/** @end */
