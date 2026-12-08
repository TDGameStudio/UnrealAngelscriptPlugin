/**
 * @version v1
 * @summary A const& TArray<float> reports Empty as Num 0.
 * @topic Containers
 *
 * ReadEmptyClearsNumFloat
 */
/**
 * @begin ReadEmptyClearsNumFloat
 * @summary A const& TArray<float> reports Empty as Num 0.
 * @topic Containers
 */
bool ReadEmptyClearsNumFloat(const TArray<float>& Values)
{
	return Values.IsEmpty() && Values.Num() == 0;
}
/** @end */
