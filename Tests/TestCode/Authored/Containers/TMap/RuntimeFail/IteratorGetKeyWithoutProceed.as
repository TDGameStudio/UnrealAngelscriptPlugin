/**
 * @summary GetKey before Proceed throws Iterator out of bounds.
 * @topic Containers, TMap, GameTest, RuntimeFail
 */

/**
 * @begin IteratorGetKeyWithoutProceed
 * @summary GetKey before Proceed throws Iterator out of bounds.
 */
void IteratorGetKeyWithoutProceed()
{
	TMap<FName, int32> Map;
	Map.Add(FName("Alpha"), 1);
	TMapIterator<FName, int32> It = Map.Iterator();
	FName Key = It.GetKey();
}
/** @end */
