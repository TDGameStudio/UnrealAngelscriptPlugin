/**
 * @version v1
 * @summary An & TArray<UObject> has every matching handle deleted by Remove.
 * @topic Containers
 *
 * MutateRemoveAllMatchesUObject
 */
/**
 * @begin MutateRemoveAllMatchesUObject
 * @summary An & TArray<UObject> has every matching handle deleted by Remove.
 * @topic Containers
 */
void MutateRemoveAllMatchesUObject(TArray<UObject>& Values)
{
	UObject Match = Values[1];
	Values.Remove(Match);
}
/** @end */
