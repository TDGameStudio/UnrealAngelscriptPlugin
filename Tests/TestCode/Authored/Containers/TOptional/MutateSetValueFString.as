/**
 * @version v1
 * @summary An & TOptional<FString> is overwritten by Set.
 * @topic Containers
 *
 * MutateSetValueFString
 */
/**
 * @begin MutateSetValueFString
 * @summary An & TOptional<FString> is overwritten by Set.
 * @topic Containers
 */
void MutateSetValueFString(TOptional<FString>& Value)
{
	Value.Set("beta");
}
/** @end */
