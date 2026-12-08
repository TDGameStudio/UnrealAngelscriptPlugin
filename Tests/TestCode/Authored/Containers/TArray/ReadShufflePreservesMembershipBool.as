/**
 * @version v1
 * @summary A const& TArray<bool> reports Shuffle membership.
 * @topic Containers
 *
 * ReadShufflePreservesMembershipBool
 */
/**
 * @begin ReadShufflePreservesMembershipBool
 * @summary A const& TArray<bool> reports Shuffle membership.
 * @topic Containers
 */
bool ReadShufflePreservesMembershipBool(const TArray<bool>& Values)
{
	return Values.Num() == 3 && Values.Contains(true) && Values.Contains(false);
}
/** @end */
