/**
 * @version v1
 * @summary An & TOptional<FVector> is unset by Reset.
 * @topic Containers
 *
 * MutateIsSetAfterSetFVector
 */
/**
 * @begin MutateIsSetAfterSetFVector
 * @summary An & TOptional<FVector> is unset by Reset.
 * @topic Containers
 */
void MutateIsSetAfterSetFVector(TOptional<FVector>& Value)
{
	Value.Reset();
}
/** @end */
