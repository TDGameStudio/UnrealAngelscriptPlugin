/**
 * @version v1
 * @summary An & TOptional<FVector> is unset by Reset.
 * @topic Containers
 *
 * MutateResetClearsFVector
 */
/**
 * @begin MutateResetClearsFVector
 * @summary An & TOptional<FVector> is unset by Reset.
 * @topic Containers
 */
void MutateResetClearsFVector(TOptional<FVector>& Value)
{
	Value.Reset();
}
/** @end */
