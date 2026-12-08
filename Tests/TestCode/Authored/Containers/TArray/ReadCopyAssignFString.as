/**
 * @version v1
 * @summary A const& TArray<FString> reports assigned element order.
 * @topic Containers
 *
 * ReadCopyAssignFString
 */
/**
 * @begin ReadCopyAssignFString
 * @summary A const& TArray<FString> reports assigned element order.
 * @topic Containers
 */
bool ReadCopyAssignFString(const TArray<FString>& Values)
{
	return Values.Num() == 2 && Values[0] == "alpha" && Values[1] == "beta";
}
/** @end */
