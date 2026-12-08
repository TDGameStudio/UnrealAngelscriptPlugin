/**
 * @version v1
 * @summary Copy assignment copies FName members and stays independent of later source mutation.
 * @topic Containers
 *
 * CopyAssignFName
 */
/**
 * @begin CopyAssignFName
 * @summary Copy assignment copies FName members and stays independent of later source mutation.
 * @topic Containers
 */
bool CopyAssignFName()
{
	TSet<FName> Other;
	Other.Add(FName("Red"));
	Other.Add(FName("Green"));
	TSet<FName> Values;
	Values = Other;
	Other.Add(FName("Blue"));
	return Values.Num() == 2
		&& Values.Contains(FName("Red"))
		&& Values.Contains(FName("Green"))
		&& !Values.Contains(FName("Blue"))
		&& Other.Num() == 3;
}
/** @end */
