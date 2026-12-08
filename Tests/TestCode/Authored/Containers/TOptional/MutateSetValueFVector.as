/**
 * @version v1
 * @summary An & TOptional<FVector> is overwritten by Set.
 * @topic Containers
 *
 * MutateSetValueFVector
 */
/**
 * @begin MutateSetValueFVector
 * @summary An & TOptional<FVector> is overwritten by Set.
 * @topic Containers
 */
void MutateSetValueFVector(TOptional<FVector>& Value)
{
	Value.Set(FVector(0.0f, 1.0f, 0.0f));
}
/** @end */
