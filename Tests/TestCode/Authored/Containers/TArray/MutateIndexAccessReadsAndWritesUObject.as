/**
 * @version v1
 * @summary An & TArray<UObject> writes one [] handle in place.
 * @topic Containers
 *
 * MutateIndexAccessReadsAndWritesUObject
 */
/**
 * @begin MutateIndexAccessReadsAndWritesUObject
 * @summary An & TArray<UObject> writes one [] handle in place.
 * @topic Containers
 */
UCLASS()
class UTArrayMutateIndexAccessReadsAndWritesUObjectHost : UObject
{
}

void MutateIndexAccessReadsAndWritesUObject(TArray<UObject>& Values)
{
	Values[1] = NewObject(GetTransientPackage(), UTArrayMutateIndexAccessReadsAndWritesUObjectHost::StaticClass(), FName("MutateIndex_Wrote"), true);
}
/** @end */
