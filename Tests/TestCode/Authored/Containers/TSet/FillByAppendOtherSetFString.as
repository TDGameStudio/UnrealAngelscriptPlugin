/**
 * @version v1
 * @summary An & TSet<FString> is filled by Append of another set.
 * @topic Containers
 *
 * FillByAppendOtherSetFString
 */
/**
 * @begin FillByAppendOtherSetFString
 * @summary An & TSet<FString> is filled by Append of another set.
 * @topic Containers
 */
void FillByAppendOtherSetFString(TSet<FString>& Result)
{
	Result.Add("alpha");
	TSet<FString> Other;
	Other.Add("gamma");
	Other.Add("delta");
	Result.Append(Other);
}
/** @end */
