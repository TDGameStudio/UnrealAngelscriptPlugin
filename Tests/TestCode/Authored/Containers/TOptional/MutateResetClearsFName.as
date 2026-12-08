/**
 * @version v1
 * @summary An & TOptional<FName> is unset by Reset.
 * @topic Containers
 *
 * MutateResetClearsFName
 */
/**
 * @begin MutateResetClearsFName
 * @summary An & TOptional<FName> is unset by Reset.
 * @topic Containers
 */
void MutateResetClearsFName(TOptional<FName>& Value)
{
	Value.Reset();
}
/** @end */
