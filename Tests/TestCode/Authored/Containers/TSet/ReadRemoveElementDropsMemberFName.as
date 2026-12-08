/**
 * @version v1
 * @summary A const& TSet<FName> reports membership after Remove.
 * @topic Containers
 *
 * ReadRemoveElementDropsMemberFName
 */
/**
 * @begin ReadRemoveElementDropsMemberFName
 * @summary A const& TSet<FName> reports membership after Remove.
 * @topic Containers
 */
bool ReadRemoveElementDropsMemberFName(const TSet<FName>& Values)
{
	return Values.Num() == 1 && Values.Contains(FName("Green")) && !Values.Contains(FName("Red"));
}
/** @end */
