/**
 * @version v1
 * @summary An & TSet<FName> receives Append of another set.
 * @topic Containers
 *
 * MutateAppendOtherSetFName
 */
/**
 * @begin MutateAppendOtherSetFName
 * @summary An & TSet<FName> receives Append of another set.
 * @topic Containers
 */
void MutateAppendOtherSetFName(TSet<FName>& Values)
{
	TSet<FName> Other;
	Other.Add(FName("Blue"));
	Other.Add(FName("Yellow"));
	Values.Append(Other);
}
/** @end */
