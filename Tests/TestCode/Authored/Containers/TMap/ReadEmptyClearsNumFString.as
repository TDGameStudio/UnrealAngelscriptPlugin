/**
 * @version v1
 * @summary A const& TMap<FString, int> reports Empty as Num 0.
 * @topic Containers
 *
 * ReadEmptyClearsNumFString
 */
/**
 * @begin ReadEmptyClearsNumFString
 * @summary A const& TMap<FString, int> reports Empty as Num 0.
 * @topic Containers
 */
bool ReadEmptyClearsNumFString(const TMap<FString, int>& Values)
{
	return Values.IsEmpty() && Values.Num() == 0;
}
/** @end */
