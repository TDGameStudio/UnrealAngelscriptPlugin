/**
 * @version v1
 * @summary An & TArray<float> is replaced by MoveAssignFrom.
 * @topic Containers
 *
 * MutateMoveAssignFromFloat
 */
/**
 * @begin MutateMoveAssignFromFloat
 * @summary An & TArray<float> is replaced by MoveAssignFrom.
 * @topic Containers
 */
void MutateMoveAssignFromFloat(TArray<float>& Values)
{
	TArray<float> Source;
	Source.Add(1.0f);
	Source.Add(2.0f);
	Values.MoveAssignFrom(Source);
}
/** @end */
