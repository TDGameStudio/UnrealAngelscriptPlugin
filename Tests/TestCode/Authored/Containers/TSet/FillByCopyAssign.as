/**
 * @version v1
 * @summary An & TSet<int32> is filled by assigning a local source set.
 * @topic Containers
 *
 * FillByCopyAssign
 */
/**
 * @begin FillByCopyAssign
 * @summary An & TSet<int32> is filled by assigning a local source set.
 * @topic Containers
 */
void FillByCopyAssign(TSet<int32>& Result)
{
	TSet<int32> Source;
	Source.Add(1);
	Source.Add(2);
	Result = Source;
}
/** @end */
