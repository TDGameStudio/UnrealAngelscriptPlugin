/**
 * @version v1
 * @summary An & TArray<UObject> overwrites Last() in place.
 * @topic Containers
 *
 * MutateLastValidIndexUObject
 */
/**
 * @begin MutateLastValidIndexUObject
 * @summary An & TArray<UObject> overwrites Last() in place.
 * @topic Containers
 */
UCLASS()
class UTArrayMutateLastValidIndexUObjectHost : UObject
{
}

void MutateLastValidIndexUObject(TArray<UObject>& Values)
{
	Values.Last() = NewObject(GetTransientPackage(), UTArrayMutateLastValidIndexUObjectHost::StaticClass(), FName("MutateLastValidIndex_Wrote"), true);
}
/** @end */
