/**
 * @version v1
 * @summary An & TArray<FString> overwrites Last() in place.
 * @topic Containers
 *
 * MutateLastValidIndexFString
 */
/**
 * @begin MutateLastValidIndexFString
 * @summary An & TArray<FString> overwrites Last() in place.
 * @topic Containers
 */
void MutateLastValidIndexFString(TArray<FString>& Values)
{
	Values.Last() = "omega";
}
/** @end */
