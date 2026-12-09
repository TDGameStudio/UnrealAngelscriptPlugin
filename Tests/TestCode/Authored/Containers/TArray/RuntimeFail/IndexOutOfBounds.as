/**
 * @summary Read [1] on a one-element array throws Array index out of bounds.
 * @topic Containers, TArray, GameHost, RuntimeFail
 */

/**
 * @begin IndexOutOfBounds
 * @summary Read [1] on a one-element array throws Array index out of bounds.
 */
int IndexOutOfBounds()
{
	TArray<int32> Values;
	Values.Add(10);
	return Values[1];
}
/** @end */
