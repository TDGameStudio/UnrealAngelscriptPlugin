/**
 * @version v1
 * @summary A const& TArray<UObject> reports reserved Max and Slack without changing Num.
 * @topic Containers
 *
 * ReadReserveGrowsMaxWithoutChangingNumUObject
 */
/**
 * @begin ReadReserveGrowsMaxWithoutChangingNumUObject
 * @summary A const& TArray<UObject> reports reserved Max and Slack without changing Num.
 * @topic Containers
 */
bool ReadReserveGrowsMaxWithoutChangingNumUObject(const TArray<UObject>& Values)
{
	return Values.Num() == 0 && Values.Max() >= 32 && Values.GetSlack() >= 32;
}
/** @end */
