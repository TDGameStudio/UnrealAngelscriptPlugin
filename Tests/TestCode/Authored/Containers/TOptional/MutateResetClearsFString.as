/**
 * @version v1
 * @summary An & TOptional<FString> is unset by Reset.
 * @topic Containers
 *
 * MutateResetClearsFString
 */
/**
 * @begin MutateResetClearsFString
 * @summary An & TOptional<FString> is unset by Reset.
 * @topic Containers
 */
void MutateResetClearsFString(TOptional<FString>& Value)
{
	Value.Reset();
}
/** @end */
