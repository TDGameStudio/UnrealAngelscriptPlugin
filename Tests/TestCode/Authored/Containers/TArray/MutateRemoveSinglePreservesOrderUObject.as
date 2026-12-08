/**
 * @version v1
 * @summary An & TArray<UObject> has its first matching handle deleted by RemoveSingle.
 * @topic Containers
 *
 * MutateRemoveSinglePreservesOrderUObject
 */
/**
 * @begin MutateRemoveSinglePreservesOrderUObject
 * @summary An & TArray<UObject> has its first matching handle deleted by RemoveSingle.
 * @topic Containers
 */
void MutateRemoveSinglePreservesOrderUObject(TArray<UObject>& Values)
{
	UObject Match = Values[1];
	Values.RemoveSingle(Match);
}
/** @end */
