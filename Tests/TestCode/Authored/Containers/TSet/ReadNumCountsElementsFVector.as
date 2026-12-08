/**
 * @version v1
 * @summary A const& TSet<FVector> reports Num of two unique members.
 * @topic Containers
 *
 * ReadNumCountsElementsFVector
 */
/**
 * @begin ReadNumCountsElementsFVector
 * @summary A const& TSet<FVector> reports Num of two unique members.
 * @topic Containers
 */
bool ReadNumCountsElementsFVector(const TSet<FVector>& Values)
{
	return Values.Num() == 2;
}
/** @end */
