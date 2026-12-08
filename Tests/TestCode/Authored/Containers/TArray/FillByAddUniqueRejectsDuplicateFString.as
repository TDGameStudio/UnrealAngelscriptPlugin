/**
 * @version v1
 * @summary An & TArray<FString> is filled by AddUnique including a skipped duplicate.
 * @topic Containers
 *
 * FillByAddUniqueRejectsDuplicateFString
 */
/**
 * @begin FillByAddUniqueRejectsDuplicateFString
 * @summary An & TArray<FString> is filled by AddUnique including a skipped duplicate.
 * @topic Containers
 */
void FillByAddUniqueRejectsDuplicateFString(TArray<FString>& Result)
{
	Result.AddUnique("alpha");
	Result.AddUnique("beta");
	Result.AddUnique("alpha");
	Result.AddUnique("gamma");
}
/** @end */
