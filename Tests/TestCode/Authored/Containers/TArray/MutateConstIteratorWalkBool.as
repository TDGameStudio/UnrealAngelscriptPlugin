/**
 * @version v1
 * @summary An & TArray<bool> is walked in place with an iterator.
 * @topic Containers
 *
 * MutateConstIteratorWalkBool
 */
/**
 * @begin MutateConstIteratorWalkBool
 * @summary An & TArray<bool> is walked in place with an iterator.
 * @topic Containers
 */
void MutateConstIteratorWalkBool(TArray<bool>& Values)
{
	TArrayIterator<bool> Iterator = Values.Iterator();
	while (Iterator.CanProceed)
	{
		Iterator.Proceed();
	}
}
/** @end */
