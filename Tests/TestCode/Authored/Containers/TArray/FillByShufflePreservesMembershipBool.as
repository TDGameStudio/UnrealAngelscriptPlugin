/**
 * @version v1
 * @summary An & TArray<bool> is filled then Shuffle permutes it.
 * @topic Containers
 *
 * FillByShufflePreservesMembershipBool
 */
/**
 * @begin FillByShufflePreservesMembershipBool
 * @summary An & TArray<bool> is filled then Shuffle permutes it.
 * @topic Containers
 */
void FillByShufflePreservesMembershipBool(TArray<bool>& Result)
{
	Result.Add(true);
	Result.Add(false);
	Result.Add(true);
	Result.Shuffle();
}
/** @end */
