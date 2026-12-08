/**
 * @version v1
 * @summary An & TArray<UObject> is walked in place with an iterator.
 * @topic Containers
 *
 * MutateConstIteratorWalkUObject
 */
/**
 * @begin MutateConstIteratorWalkUObject
 * @summary An & TArray<UObject> is walked in place with an iterator.
 * @topic Containers
 */
void MutateConstIteratorWalkUObject(TArray<UObject>& Values)
{
	TArrayIterator<UObject> Iterator = Values.Iterator();
	while (Iterator.CanProceed)
	{
		Iterator.Proceed();
	}
}
/** @end */
