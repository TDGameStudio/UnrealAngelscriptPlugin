/**
 * @version v1
 * @summary An & TOptional<FVector> is filled so Get returns the stored value.
 * @topic Containers
 *
 * FillByGetReturnsStoredValueFVector
 */
/**
 * @begin FillByGetReturnsStoredValueFVector
 * @summary An & TOptional<FVector> is filled so Get returns the stored value.
 * @topic Containers
 */
void FillByGetReturnsStoredValueFVector(TOptional<FVector>& Result)
{
	Result.Set(FVector(1.0f, 0.0f, 0.0f));
}
/** @end */
