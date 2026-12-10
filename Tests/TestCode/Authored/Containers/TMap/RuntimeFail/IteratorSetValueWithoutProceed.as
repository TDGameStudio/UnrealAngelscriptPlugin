/**
 * @summary SetValue before Proceed throws Iterator out of bounds.
 * @topic Containers, TMap, GameTest, RuntimeFail
 */

/**
 * @begin IteratorSetValueWithoutProceed
 * @summary SetValue before Proceed throws Iterator out of bounds.
 */
void IteratorSetValueWithoutProceed()
{
	TMap<FName, int32> Map;
	Map.Add(FName("Alpha"), 1);
	TMapIterator<FName, int32> It = Map.Iterator();
	It.SetValue(8);
}
/** @end */
