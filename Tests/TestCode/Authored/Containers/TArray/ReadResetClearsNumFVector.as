/**
 * @version v1
 * @summary A const& TArray<FVector> reports empty after Reset.
 * @topic Containers
 *
 * ReadResetClearsNumFVector
 */
/**
 * @begin ReadResetClearsNumFVector
 * @summary A const& TArray<FVector> reports empty after Reset.
 * @topic Containers
 */
bool ReadResetClearsNumFVector(const TArray<FVector>& Values)
{
	return Values.Num() == 0 && Values.IsEmpty();
}
/** @end */
