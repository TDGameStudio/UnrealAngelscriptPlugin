/**
 * @summary SetNumZeroed is not valid for FString.
 * @topic Containers, TArray, GameTest, RuntimeFail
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
