/**
 * @version v1
 * @summary A const& TOptional<FName> copies by assignment and compares equal.
 * @topic Containers
 *
 * ReadCopyAssignFName
 */
/**
 * @begin ReadCopyAssignFName
 * @summary A const& TOptional<FName> copies by assignment and compares equal.
 * @topic Containers
 */
bool ReadCopyAssignFName(const TOptional<FName>& Value)
{
	TOptional<FName> Copy;
	Copy = Value;
	TOptional<FName> Expected;
	Expected.Set(FName("Red"));
	return Copy.IsSet() && Copy == Expected && Copy.GetValue() == FName("Red");
}
/** @end */
