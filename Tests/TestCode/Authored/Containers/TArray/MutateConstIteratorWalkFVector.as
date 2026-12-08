/**
 * @version v1
 * @summary An & TArray<FVector> is walked in place with an iterator.
 * @topic Containers
 *
 * MutateConstIteratorWalkFVector
 */
/**
 * @begin MutateConstIteratorWalkFVector
 * @summary An & TArray<FVector> is walked in place with an iterator.
 * @topic Containers
 */
void MutateConstIteratorWalkFVector(TArray<FVector>& Values)
{
	TArrayIterator<FVector> Iterator = Values.Iterator();
	while (Iterator.CanProceed)
	{
		Iterator.Proceed();
	}
}
/** @end */
