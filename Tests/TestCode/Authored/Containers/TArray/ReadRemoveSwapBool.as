/**
 * @version v1
 * @summary A const& TArray<bool> reports membership after RemoveSwap deleted every match.
 * @topic Containers
 *
 * ReadRemoveSwapBool
 */
/**
 * @begin ReadRemoveSwapBool
 * @summary A const& TArray<bool> reports membership after RemoveSwap deleted every match.
 * @topic Containers
 */
bool ReadRemoveSwapBool(const TArray<bool>& Values)
{
	return Values.Num() == 2 && !Values.Contains(true) && Values.Contains(false);
}
/** @end */
