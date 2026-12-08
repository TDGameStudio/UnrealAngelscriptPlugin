/**
 * @version v1
 * @summary An & TArray<FString> is filled then Shuffle permutes it.
 * @topic Containers
 *
 * FillByShufflePreservesMembershipFString
 */
/**
 * @begin FillByShufflePreservesMembershipFString
 * @summary An & TArray<FString> is filled then Shuffle permutes it.
 * @topic Containers
 */
void FillByShufflePreservesMembershipFString(TArray<FString>& Result)
{
	Result.Add("alpha");
	Result.Add("beta");
	Result.Add("gamma");
	Result.Shuffle();
}
/** @end */
