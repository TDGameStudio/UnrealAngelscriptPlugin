/**
 * @version v1
 * @summary An & TOptional<FVector> is rewritten through GetValue.
 * @topic Containers
 *
 * MutateGetValueReturnsStoredIntFVector
 */
/**
 * @begin MutateGetValueReturnsStoredIntFVector
 * @summary An & TOptional<FVector> is rewritten through GetValue.
 * @topic Containers
 */
void MutateGetValueReturnsStoredIntFVector(TOptional<FVector>& Value)
{
	Value.GetValue() = FVector(0.0f, 1.0f, 0.0f);
}
/** @end */
