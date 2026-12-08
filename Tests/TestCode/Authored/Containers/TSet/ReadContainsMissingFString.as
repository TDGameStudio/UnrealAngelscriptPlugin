/**
 * @version v1
 * @summary A const& TSet<FString> reports Contains false for an absent member.
 * @topic Containers
 *
 * ReadContainsMissingFString
 */
/**
 * @begin ReadContainsMissingFString
 * @summary A const& TSet<FString> reports Contains false for an absent member.
 * @topic Containers
 */
bool ReadContainsMissingFString(const TSet<FString>& Values)
{
	return !Values.Contains("missing") && Values.Contains("alpha");
}
/** @end */
