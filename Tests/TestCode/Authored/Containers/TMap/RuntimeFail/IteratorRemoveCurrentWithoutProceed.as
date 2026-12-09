/**
 * @summary RemoveCurrent before Proceed throws Iterator out of bounds.
 * @topic Containers, TMap, GameHost, RuntimeFail
 */

/**
 * @begin IteratorRemoveCurrentWithoutProceed
 * @summary RemoveCurrent before Proceed throws Iterator out of bounds.
 */
void IteratorRemoveCurrentWithoutProceed()
{
	TMap<FName, int32> Map;
	Map.Add(FName("Alpha"), 1);
	TMapIterator<FName, int32> It = Map.Iterator();
	It.RemoveCurrent();
}
/** @end */
