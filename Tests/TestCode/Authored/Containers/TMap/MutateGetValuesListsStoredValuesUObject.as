/**
 * @version v1
 * @summary An & TMap<int, UObject> Adds one pair so GetValues Num becomes 3.
 * @topic Containers
 *
 * MutateGetValuesListsStoredValuesUObject
 */
/**
 * @begin MutateGetValuesListsStoredValuesUObject
 * @summary An & TMap<int, UObject> Adds one pair so GetValues Num becomes 3.
 * @topic Containers
 */
UCLASS()
class UTMapMutateGetValuesListsStoredValuesUObjectHost : UObject
{
}

void MutateGetValuesListsStoredValuesUObject(TMap<int, UObject>& Values)
{
	Values.Add(30, NewObject(GetTransientPackage(), UTMapMutateGetValuesListsStoredValuesUObjectHost::StaticClass(), FName("GetValues_Mutate"), true));
}
/** @end */
