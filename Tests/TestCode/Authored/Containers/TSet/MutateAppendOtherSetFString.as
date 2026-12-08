/**
 * @version v1
 * @summary An & TSet<FString> receives Append of another set.
 * @topic Containers
 *
 * MutateAppendOtherSetFString
 */
/**
 * @begin MutateAppendOtherSetFString
 * @summary An & TSet<FString> receives Append of another set.
 * @topic Containers
 */
void MutateAppendOtherSetFString(TSet<FString>& Values)
{
	TSet<FString> Other;
	Other.Add("gamma");
	Other.Add("delta");
	Values.Append(Other);
}
/** @end */
