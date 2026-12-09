/**
 * @summary Last(1) on a one-element array throws Array index out of bounds.
 * @topic Containers, TArray, GameHost, RuntimeFail
 */

/**
 * @begin LastIndexFromEndOutOfBounds
 * @summary Last(1) on a one-element array throws Array index out of bounds.
 */
int LastIndexFromEndOutOfBounds()
{
	TArray<int32> Values;
	Values.Add(10);
	return Values.Last(1);
}
/** @end */
