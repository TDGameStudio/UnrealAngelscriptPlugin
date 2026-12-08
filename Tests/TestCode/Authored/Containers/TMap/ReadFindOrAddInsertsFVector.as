/**
 * @version v1
 * @summary A const& TMap<int, FVector> reports pairs inserted by FindOrAdd.
 * @topic Containers
 *
 * ReadFindOrAddInsertsFVector
 */
/**
 * @begin ReadFindOrAddInsertsFVector
 * @summary A const& TMap<int, FVector> reports pairs inserted by FindOrAdd.
 * @topic Containers
 */
bool ReadFindOrAddInsertsFVector(const TMap<int, FVector>& Values)
{
	return Values.Num() == 3 && Values.Contains(1) && Values.Contains(2) && Values.Contains(3);
}
/** @end */
