/**
 * @version v1
 * @summary An & TOptional<UObject> is overwritten by Set of a new handle.
 * @topic Containers
 *
 * MutateSetValueUObject
 */
/**
 * @begin MutateSetValueUObject
 * @summary An & TOptional<UObject> is overwritten by Set of a new handle.
 * @topic Containers
 */
UCLASS()
class UTOptionalMutateSetValueUObjectHost : UObject
{
}

void MutateSetValueUObject(TOptional<UObject>& Value)
{
	Value.Set(NewObject(GetTransientPackage(), UTOptionalMutateSetValueUObjectHost::StaticClass(), FName("MutateSetValue_Replace"), true));
}
/** @end */
