/**
 * @summary Last on an empty array throws Array index out of bounds.
 * @topic Containers, TArray, GameHost, RuntimeFail
 */

/**
 * @begin LastOutOfBounds
 * @summary Last on an empty array throws Array index out of bounds.
 */
int LastOutOfBounds()
{
	TArray<int32> Values;
	return Values.Last();
}
/** @end */
