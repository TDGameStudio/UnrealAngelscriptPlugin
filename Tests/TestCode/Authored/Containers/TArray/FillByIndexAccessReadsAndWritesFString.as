/**
 * @version v1
 * @summary An & TArray<FString> is filled then [] writes one slot.
 * @topic Containers
 *
 * FillByIndexAccessReadsAndWritesFString
 */
/**
 * @begin FillByIndexAccessReadsAndWritesFString
 * @summary An & TArray<FString> is filled then [] writes one slot.
 * @topic Containers
 */
void FillByIndexAccessReadsAndWritesFString(TArray<FString>& Result)
{
	Result.Add("alpha");
	Result.Add("beta");
	Result.Add("gamma");
	Result[1] = "omega";
}
/** @end */
