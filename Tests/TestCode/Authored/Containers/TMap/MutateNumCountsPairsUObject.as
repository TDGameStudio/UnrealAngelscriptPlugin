/**
 * @version v1
 * @summary An & TMap<int, UObject> Adds one pair so Num becomes 3.
 * @topic Containers
 *
 * MutateNumCountsPairsUObject
 */
/**
 * @begin MutateNumCountsPairsUObject
 * @summary An & TMap<int, UObject> Adds one pair so Num becomes 3.
 * @topic Containers
 */
UCLASS()
class UTMapMutateNumCountsPairsUObjectHost : UObject
{
}

void MutateNumCountsPairsUObject(TMap<int, UObject>& Values)
{
	Values.Add(30, NewObject(GetTransientPackage(), UTMapMutateNumCountsPairsUObjectHost::StaticClass(), FName("Num_Mutate"), true));
}
/** @end */
