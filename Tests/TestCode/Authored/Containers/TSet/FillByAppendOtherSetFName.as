/**
 * @version v1
 * @summary An & TSet<FName> is filled by Append of another set.
 * @topic Containers
 *
 * FillByAppendOtherSetFName
 */
/**
 * @begin FillByAppendOtherSetFName
 * @summary An & TSet<FName> is filled by Append of another set.
 * @topic Containers
 */
void FillByAppendOtherSetFName(TSet<FName>& Result)
{
	Result.Add(FName("Red"));
	TSet<FName> Other;
	Other.Add(FName("Blue"));
	Other.Add(FName("Yellow"));
	Result.Append(Other);
}
/** @end */
