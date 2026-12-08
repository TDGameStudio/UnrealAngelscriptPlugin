/**
 * @version v1
 * @summary Append unions another FName set and leaves the source unchanged.
 * @topic Containers
 *
 * AppendOtherSetFName
 */
/**
 * @begin AppendOtherSetFName
 * @summary Append unions another FName set and leaves the source unchanged.
 * @topic Containers
 */
bool AppendOtherSetFName()
{
	TSet<FName> Values;
	Values.Add(FName("Red"));
	TSet<FName> Other;
	Other.Add(FName("Blue"));
	Other.Add(FName("Yellow"));
	Values.Append(Other);
	return Values.Num() == 3
		&& Values.Contains(FName("Red"))
		&& Values.Contains(FName("Blue"))
		&& Values.Contains(FName("Yellow"))
		&& Other.Num() == 2;
}
/** @end */
