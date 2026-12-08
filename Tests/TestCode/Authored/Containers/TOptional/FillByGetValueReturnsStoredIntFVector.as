/**
 * @version v1
 * @summary An & TOptional<FVector> is filled so GetValue can read it.
 * @topic Containers
 *
 * FillByGetValueReturnsStoredIntFVector
 */
/**
 * @begin FillByGetValueReturnsStoredIntFVector
 * @summary An & TOptional<FVector> is filled so GetValue can read it.
 * @topic Containers
 */
void FillByGetValueReturnsStoredIntFVector(TOptional<FVector>& Result)
{
	Result.Set(FVector(1.0f, 0.0f, 0.0f));
}
/** @end */
