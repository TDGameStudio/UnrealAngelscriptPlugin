/**
 * @version v1
 * @summary An & TOptional<FVector> is overwritten by copy assignment.
 * @topic Containers
 *
 * MutateCopyAssignFVector
 */
/**
 * @begin MutateCopyAssignFVector
 * @summary An & TOptional<FVector> is overwritten by copy assignment.
 * @topic Containers
 */
void MutateCopyAssignFVector(TOptional<FVector>& Value)
{
	TOptional<FVector> Other;
	Other.Set(FVector(0.0f, 1.0f, 0.0f));
	Value = Other;
}
/** @end */
