/**
 * @version v1
 * @summary A const& TArray<FString> reports Empty as Num 0.
 * @topic Containers
 *
 * ReadEmptyClearsNumFString
 */
/**
 * @begin ReadEmptyClearsNumFString
 * @summary A const& TArray<FString> reports Empty as Num 0.
 * @topic Containers
 */
bool ReadEmptyClearsNumFString(const TArray<FString>& Values)
{
	return Values.IsEmpty() && Values.Num() == 0;
}
/** @end */
