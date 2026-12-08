/**
 * @version v1
 * @summary A const& TSet<FString> reports Append membership.
 * @topic Containers
 *
 * ReadAppendOtherSetFString
 */
/**
 * @begin ReadAppendOtherSetFString
 * @summary A const& TSet<FString> reports Append membership.
 * @topic Containers
 */
bool ReadAppendOtherSetFString(const TSet<FString>& Values)
{
	return Values.Num() == 3 && Values.Contains("alpha") && Values.Contains("gamma") && Values.Contains("delta");
}
/** @end */
