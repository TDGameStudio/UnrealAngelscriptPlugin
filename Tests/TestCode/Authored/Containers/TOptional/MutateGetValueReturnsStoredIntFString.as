/**
 * @version v1
 * @summary An & TOptional<FString> is rewritten through GetValue.
 * @topic Containers
 *
 * MutateGetValueReturnsStoredIntFString
 */
/**
 * @begin MutateGetValueReturnsStoredIntFString
 * @summary An & TOptional<FString> is rewritten through GetValue.
 * @topic Containers
 */
void MutateGetValueReturnsStoredIntFString(TOptional<FString>& Value)
{
	Value.GetValue() = "beta";
}
/** @end */
