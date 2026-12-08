/**
 * @version v1
 * @summary A const& TMap<int, FVector> reports empty after Reset.
 * @topic Containers
 *
 * ReadResetClearsNumFVector
 */
/**
 * @begin ReadResetClearsNumFVector
 * @summary A const& TMap<int, FVector> reports empty after Reset.
 * @topic Containers
 */
bool ReadResetClearsNumFVector(const TMap<int, FVector>& Values)
{
	return Values.Num() == 0 && Values.IsEmpty();
}
/** @end */
