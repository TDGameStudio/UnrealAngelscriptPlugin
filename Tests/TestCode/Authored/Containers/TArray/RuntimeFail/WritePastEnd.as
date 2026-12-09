/**
 * @summary Write [1] on a one-element array throws Array index out of bounds.
 * @topic Containers, TArray, GameHost, RuntimeFail
 */

/**
 * @begin WritePastEnd
 * @summary Write [1] on a one-element array throws Array index out of bounds.
 */
void WritePastEnd()
{
	TArray<int32> Values;
	Values.Add(10);
	Values[1] = 20;
}
/** @end */
