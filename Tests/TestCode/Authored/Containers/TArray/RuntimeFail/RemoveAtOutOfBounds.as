/**
 * @summary RemoveAt(1) on a one-element array throws Array index out of bounds.
 * @topic Containers, TArray, GameTest, RuntimeFail
 */

/**
 * @begin RemoveAtOutOfBounds
 * @summary RemoveAt(1) on a one-element array throws Array index out of bounds.
 */
void RemoveAtOutOfBounds()
{
	TArray<int32> Values;
	Values.Add(10);
	Values.RemoveAt(1);
}
/** @end */
