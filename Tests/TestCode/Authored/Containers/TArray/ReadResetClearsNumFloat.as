/**
 * @version v1
 * @summary A const& TArray<float> reports empty after Reset.
 * @topic Containers
 *
 * ReadResetClearsNumFloat
 */
/**
 * @begin ReadResetClearsNumFloat
 * @summary A const& TArray<float> reports empty after Reset.
 * @topic Containers
 */
bool ReadResetClearsNumFloat(const TArray<float>& Values)
{
	return Values.Num() == 0 && Values.IsEmpty();
}
/** @end */
