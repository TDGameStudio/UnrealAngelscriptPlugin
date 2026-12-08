/**
 * @version v1
 * @summary An & TOptional<UObject> is overwritten so Get returns the new stored handle.
 * @topic Containers
 *
 * MutateGetReturnsStoredValueUObject
 */
/**
 * @begin MutateGetReturnsStoredValueUObject
 * @summary An & TOptional<UObject> is overwritten so Get returns the new stored handle.
 * @topic Containers
 */
UCLASS()
class UTOptionalMutateGetReturnsStoredValueUObjectHost : UObject
{
}

void MutateGetReturnsStoredValueUObject(TOptional<UObject>& Value)
{
	Value.Set(NewObject(GetTransientPackage(), UTOptionalMutateGetReturnsStoredValueUObjectHost::StaticClass(), FName("MutateGetReturnsStoredValue_Replace"), true));
}
/** @end */
