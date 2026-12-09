/**
 * @summary Iterator.Proceed throws Iterator out of bounds. after the last member.
 * @topic Containers, TSet, GameHost, RuntimeFail
 */

/**
 * @begin IteratorProceedPastEnd
 * @summary Iterator.Proceed throws Iterator out of bounds. after the last member.
 */
void IteratorProceedPastEnd()
{
	TSet<int> Values;
	Values.Add(10);
	TSetIterator<int> It = Values.Iterator();
	It.Proceed();
	It.Proceed();
}
/** @end */
