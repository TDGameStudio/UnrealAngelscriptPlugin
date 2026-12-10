/**
 * @summary SetNum with a negative size throws Invalid negative Num.
 * @topic Containers, TArray, GameTest, RuntimeFail
 */

/**
 * @begin SetNumNegative
 * @summary SetNum with a negative size throws Invalid negative Num.
 */
void SetNumNegative()
{
	TArray<int32> Values;
	Values.SetNum(-1);
}
/** @end */
