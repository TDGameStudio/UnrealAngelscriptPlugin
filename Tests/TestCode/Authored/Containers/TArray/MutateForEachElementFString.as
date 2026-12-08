/**
 * @version v1
 * @summary An & TArray<FString> appends a marker in place by range-for ref.
 * @topic Containers
 *
 * MutateForEachElementFString
 */
/**
 * @begin MutateForEachElementFString
 * @summary An & TArray<FString> appends a marker in place by range-for ref.
 * @topic Containers
 */
void MutateForEachElementFString(TArray<FString>& Values)
{
	for (FString& Value : Values)
	{
		Value = Value + "!";
	}
}
/** @end */
