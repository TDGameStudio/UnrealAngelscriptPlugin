/**
 * @version v1
 * @summary An & TMap<int, int> writes an existing key through bracket access.
 * @topic Containers
 *
 * MutateIndexAccessReadsStoredValue
 */
/**
 * @begin MutateIndexAccessReadsStoredValue
 * @summary An & TMap<int, int> writes an existing key through bracket access.
 * @topic Containers
 */
void MutateIndexAccessReadsStoredValue(TMap<int, int>& Values)
{
	Values[10] = 999;
}
/** @end */
