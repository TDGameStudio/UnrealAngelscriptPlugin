/**
 * @version v1
 * @summary An & TArray<FString> writes one [] slot in place.
 * @topic Containers
 *
 * MutateIndexAccessReadsAndWritesFString
 */
/**
 * @begin MutateIndexAccessReadsAndWritesFString
 * @summary An & TArray<FString> writes one [] slot in place.
 * @topic Containers
 */
void MutateIndexAccessReadsAndWritesFString(TArray<FString>& Values)
{
	Values[1] = "omega";
}
/** @end */
