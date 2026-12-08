/**
 * @version v1
 * @summary A const& TSet<FName> reports assigned membership.
 * @topic Containers
 *
 * ReadCopyAssignFName
 */
/**
 * @begin ReadCopyAssignFName
 * @summary A const& TSet<FName> reports assigned membership.
 * @topic Containers
 */
bool ReadCopyAssignFName(const TSet<FName>& Values)
{
	return Values.Num() == 2 && Values.Contains(FName("Red")) && Values.Contains(FName("Green"));
}
/** @end */
