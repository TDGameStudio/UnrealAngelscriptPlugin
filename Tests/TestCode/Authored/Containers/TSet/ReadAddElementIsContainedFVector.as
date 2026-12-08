/**
 * @version v1
 * @summary A const& TSet<FVector> reports Add membership.
 * @topic Containers
 *
 * ReadAddElementIsContainedFVector
 */
/**
 * @begin ReadAddElementIsContainedFVector
 * @summary A const& TSet<FVector> reports Add membership.
 * @topic Containers
 */
bool ReadAddElementIsContainedFVector(const TSet<FVector>& Values)
{
	return Values.Num() == 3
		&& Values.Contains(FVector(1.0f, 0.0f, 0.0f))
		&& Values.Contains(FVector(0.0f, 1.0f, 0.0f))
		&& Values.Contains(FVector(0.0f, 0.0f, 1.0f));
}
/** @end */
