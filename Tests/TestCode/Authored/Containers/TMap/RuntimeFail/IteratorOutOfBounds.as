/**
 * @summary Proceed on an empty iterator throws Iterator out of bounds.
 * @topic Containers, TMap, GameTest, RuntimeFail
 */

/**
 * @begin IteratorOutOfBounds
 * @summary Proceed on an empty iterator throws Iterator out of bounds.
 */
void IteratorOutOfBounds()
{
	TMap<int, int> Values;
	TMapIterator<int, int> It = Values.Iterator();
	It.Proceed();
}
/** @end */
