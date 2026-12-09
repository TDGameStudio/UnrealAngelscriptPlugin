/**
 * @summary Write [-1] throws Array index out of bounds.
 * @topic Containers, TArray, GameHost, RuntimeFail
 */

/**
 * @begin WriteNegativeIndex
 * @summary Write [-1] throws Array index out of bounds.
 */
void WriteNegativeIndex()
{
	TArray<int32> Values;
	Values.Add(10);
	Values[-1] = 20;
}
/** @end */
