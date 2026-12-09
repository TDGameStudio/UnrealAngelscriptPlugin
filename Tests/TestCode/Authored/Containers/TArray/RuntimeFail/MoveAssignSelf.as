/**
 * @summary MoveAssignFrom the same array throws Cannot move assign an array into itself.
 * @topic Containers, TArray, GameHost, RuntimeFail
 */

/**
 * @begin MoveAssignSelf
 * @summary MoveAssignFrom the same array throws Cannot move assign an array into itself.
 */
void MoveAssignSelf()
{
	TArray<int32> Values;
	Values.Add(1);
	Values.MoveAssignFrom(Values);
}
/** @end */
