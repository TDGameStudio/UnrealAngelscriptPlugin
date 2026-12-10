/**
 * @summary Swap with a negative first index throws Array index out of bounds.
 * @topic Containers, TArray, GameTest, RuntimeFail
 */

/**
 * @begin SwapOutOfBounds
 * @summary Swap with a negative first index throws Array index out of bounds.
 */
void SwapOutOfBounds()
{
	TArray<int32> Values;
	Values.Add(10);
	Values.Swap(-1, 0);
}
/** @end */
