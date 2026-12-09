/**
 * @summary SetNumZeroed with a negative size throws Invalid negative Num.
 * @topic Containers, TArray, GameHost, RuntimeFail
 */

/**
 * @begin SetNumZeroedNegative
 * @summary SetNumZeroed with a negative size throws Invalid negative Num.
 */
void SetNumZeroedNegative()
{
	TArray<int32> Values;
	Values.SetNumZeroed(-1);
}
/** @end */
