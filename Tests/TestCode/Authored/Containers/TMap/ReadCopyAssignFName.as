/**
 * @version v1
 * @summary A const& TMap<FName, int> reports assigned pairs.
 * @topic Containers
 *
 * ReadCopyAssignFName
 */
/**
 * @begin ReadCopyAssignFName
 * @summary A const& TMap<FName, int> reports assigned pairs.
 * @topic Containers
 */
bool ReadCopyAssignFName(const TMap<FName, int>& Values)
{
	return Values.Num() == 3
		&& Values.Contains(FName("Red")) && Values.Contains(FName("Green")) && Values.Contains(FName("Blue"))
		&& Values[FName("Red")] == 1 && Values[FName("Green")] == 2 && Values[FName("Blue")] == 3;
}
/** @end */
