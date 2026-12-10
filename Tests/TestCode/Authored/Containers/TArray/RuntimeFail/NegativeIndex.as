/**
 * @summary Read [-1] throws Array index out of bounds.
 * @topic Containers, TArray, GameTest, RuntimeFail
 */

/**
 * @begin NegativeIndex
 * @summary Read [-1] throws Array index out of bounds.
 */
int NegativeIndex()
{
	TArray<int32> Values;
	Values.Add(10);
	return Values[-1];
}
/** @end */
