/**
 * @version v1
 * @summary An & TOptional<FString> is overwritten so Get returns the new stored value.
 * @topic Containers
 *
 * MutateGetReturnsStoredValueFString
 */
/**
 * @begin MutateGetReturnsStoredValueFString
 * @summary An & TOptional<FString> is overwritten so Get returns the new stored value.
 * @topic Containers
 */
void MutateGetReturnsStoredValueFString(TOptional<FString>& Value)
{
	Value.Set("beta");
}
/** @end */
