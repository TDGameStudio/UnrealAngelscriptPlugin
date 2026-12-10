/**
 * @summary Iterator.Proceed throws Iterator out of bounds. when there is no current element.
 * @topic Containers, TSet, GameTest, RuntimeFail
 */

/**
 * @begin IteratorOutOfBounds
 * @summary Iterator.Proceed throws Iterator out of bounds. when there is no current element.
 */
int IteratorOutOfBounds()
{
	TSet<int> Values;
	TSetIterator<int> It = Values.Iterator();
	return It.Proceed();
}
/** @end */
