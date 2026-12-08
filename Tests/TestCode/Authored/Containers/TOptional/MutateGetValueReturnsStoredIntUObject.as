/**
 * @version v1
 * @summary An & TOptional<UObject> is rewritten through GetValue.
 * @topic Containers
 *
 * MutateGetValueReturnsStoredIntUObject
 */
/**
 * @begin MutateGetValueReturnsStoredIntUObject
 * @summary An & TOptional<UObject> is rewritten through GetValue.
 * @topic Containers
 */
UCLASS()
class UTOptionalMutateGetValueReturnsStoredIntUObjectHost : UObject
{
}

void MutateGetValueReturnsStoredIntUObject(TOptional<UObject>& Value)
{
	Value.GetValue() = NewObject(GetTransientPackage(), UTOptionalMutateGetValueReturnsStoredIntUObjectHost::StaticClass(), FName("MutateGetValueReturnsStoredInt_Replace"), true);
}
/** @end */
