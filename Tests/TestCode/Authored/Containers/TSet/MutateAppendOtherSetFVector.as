/**
 * @version v1
 * @summary An & TSet<FVector> receives Append of another set.
 * @topic Containers
 *
 * MutateAppendOtherSetFVector
 */
/**
 * @begin MutateAppendOtherSetFVector
 * @summary An & TSet<FVector> receives Append of another set.
 * @topic Containers
 */
void MutateAppendOtherSetFVector(TSet<FVector>& Values)
{
	TSet<FVector> Other;
	Other.Add(FVector(0.0f, 0.0f, 1.0f));
	Other.Add(FVector(1.0f, 1.0f, 0.0f));
	Values.Append(Other);
}
/** @end */
