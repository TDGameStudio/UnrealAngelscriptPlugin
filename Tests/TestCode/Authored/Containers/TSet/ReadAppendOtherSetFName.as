/**
 * @version v1
 * @summary A const& TSet<FName> reports Append membership.
 * @topic Containers
 *
 * ReadAppendOtherSetFName
 */
/**
 * @begin ReadAppendOtherSetFName
 * @summary A const& TSet<FName> reports Append membership.
 * @topic Containers
 */
bool ReadAppendOtherSetFName(const TSet<FName>& Values)
{
	return Values.Num() == 3 && Values.Contains(FName("Red")) && Values.Contains(FName("Blue")) && Values.Contains(FName("Yellow"));
}
/** @end */
