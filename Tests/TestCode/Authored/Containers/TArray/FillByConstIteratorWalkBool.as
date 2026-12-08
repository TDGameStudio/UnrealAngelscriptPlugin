/**
 * @version v1
 * @summary An & TArray<bool> is filled then walked with an iterator.
 * @topic Containers
 *
 * FillByConstIteratorWalkBool
 */
/**
 * @begin FillByConstIteratorWalkBool
 * @summary An & TArray<bool> is filled then walked with an iterator.
 * @topic Containers
 */
void FillByConstIteratorWalkBool(TArray<bool>& Result)
{
	Result.Add(false);
	Result.Add(true);
	TArrayIterator<bool> Iterator = Result.Iterator();
	while (Iterator.CanProceed)
	{
		Iterator.Proceed();
	}
}
/** @end */
