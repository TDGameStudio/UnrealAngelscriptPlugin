/**
 * @version v1
 * @summary A const& TSet<FString> reports Empty as Num 0.
 * @topic Containers
 *
 * ReadEmptyClearsNumFString
 */
/**
 * @begin ReadEmptyClearsNumFString
 * @summary A const& TSet<FString> reports Empty as Num 0.
 * @topic Containers
 */
bool ReadEmptyClearsNumFString(const TSet<FString>& Values)
{
	return Values.IsEmpty() && Values.Num() == 0;
}
/** @end */
