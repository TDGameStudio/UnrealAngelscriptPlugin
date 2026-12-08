/**
 * @version v1
 * @summary An & TArray<int32> is filled then walked with an iterator.
 * @topic Containers
 *
 * FillByConstIteratorWalk
 */
/**
 * @begin FillByConstIteratorWalk
 * @summary An & TArray<int32> is filled then walked with an iterator.
 * @topic Containers
 */
void FillByConstIteratorWalk(TArray<int32>& Result)
{
	Result.Add(1);
	Result.Add(2);
	Result.Add(3);
	TArrayIterator<int32> Iterator = Result.Iterator();
	while (Iterator.CanProceed)
	{
		Iterator.Proceed();
	}
}
/** @end */
