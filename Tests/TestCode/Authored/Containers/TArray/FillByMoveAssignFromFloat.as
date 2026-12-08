/**
 * @version v1
 * @summary An & TArray<float> is filled by MoveAssignFrom of a local source.
 * @topic Containers
 *
 * FillByMoveAssignFromFloat
 */
/**
 * @begin FillByMoveAssignFromFloat
 * @summary An & TArray<float> is filled by MoveAssignFrom of a local source.
 * @topic Containers
 */
void FillByMoveAssignFromFloat(TArray<float>& Result)
{
	TArray<float> Source;
	Source.Add(1.0f);
	Source.Add(2.0f);
	Source.Add(3.0f);
	Result.MoveAssignFrom(Source);
}
/** @end */
