/**
 * @summary RemoveAtSwap(1) on a one-element array throws Array index out of bounds.
 * @topic Containers, TArray, GameHost, RuntimeFail
 */

/**
 * @begin RemoveAtSwapOutOfBounds
 * @summary RemoveAtSwap(1) on a one-element array throws Array index out of bounds.
 */
void RemoveAtSwapOutOfBounds()
{
	TArray<int32> Values;
	Values.Add(10);
	Values.RemoveAtSwap(1);
}
/** @end */
