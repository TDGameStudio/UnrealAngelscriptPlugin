/**
 * @version v1
 * @summary A const& TArray<int32> reports Empty as Num 0.
 * @topic Containers
 *
 * ReadEmptyClearsNum
 */
/**
 * @begin ReadEmptyClearsNum
 * @summary A const& TArray<int32> reports Empty as Num 0.
 * @topic Containers
 */
bool ReadEmptyClearsNum(const TArray<int32>& Values)
{
	return Values.IsEmpty() && Values.Num() == 0;
}
/** @end */
