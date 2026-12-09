/**
 * @summary Read [0] on an empty array throws Array index out of bounds.
 * @topic Containers, TArray, GameHost, RuntimeFail
 */

/**
 * @begin EmptyIndex
 * @summary Read [0] on an empty array throws Array index out of bounds.
 */
int EmptyIndex()
{
	TArray<int32> Values;
	return Values[0];
}
/** @end */
