/**
 * @summary Proceed after the last element throws Iterator out of bounds.
 * @topic Containers, TArray, GameHost, RuntimeFail
 */

/**
 * @begin IteratorProceedPastEnd
 * @summary Proceed after the last element throws Iterator out of bounds.
 */
int IteratorProceedPastEnd()
{
	TArray<int32> Values;
	Values.Add(10);
	TArrayIterator<int32> It = Values.Iterator();
	It.Proceed();
	return It.Proceed();
}
/** @end */
