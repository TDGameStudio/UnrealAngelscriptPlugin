/**
 * @version v1
 * @summary An & TArray<int32> is filled by MoveAssignFrom of a local source.
 * @topic Containers
 *
 * FillByMoveAssignFrom
 */
/**
 * @begin FillByMoveAssignFrom
 * @summary An & TArray<int32> is filled by MoveAssignFrom of a local source.
 * @topic Containers
 */
void FillByMoveAssignFrom(TArray<int32>& Result)
{
	TArray<int32> Source;
	Source.Add(1);
	Source.Add(2);
	Source.Add(3);
	Result.MoveAssignFrom(Source);
}
/** @end */
