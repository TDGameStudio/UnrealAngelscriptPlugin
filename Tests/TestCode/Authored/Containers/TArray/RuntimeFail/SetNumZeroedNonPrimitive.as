/**
 * @summary SetNumZeroed is not valid for FString.
 * @topic Containers, TArray, GameHost, RuntimeFail
 */

/**
 * @begin SetNumZeroedNonPrimitive
 * @summary SetNumZeroed is not valid for FString.
 */
void SetNumZeroedNonPrimitive()
{
	TArray<FString> Values;
	Values.SetNumZeroed(2);
}
/** @end */
