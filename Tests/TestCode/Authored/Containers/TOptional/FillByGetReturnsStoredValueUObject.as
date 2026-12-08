/**
 * @version v1
 * @summary An & TOptional<UObject> is filled so Get returns the stored handle.
 * @topic Containers
 *
 * FillByGetReturnsStoredValueUObject
 */
/**
 * @begin FillByGetReturnsStoredValueUObject
 * @summary An & TOptional<UObject> is filled so Get returns the stored handle.
 * @topic Containers
 */
UCLASS()
class UTOptionalFillByGetReturnsStoredValueUObjectHost : UObject
{
}

void FillByGetReturnsStoredValueUObject(TOptional<UObject>& Result)
{
	Result.Set(NewObject(GetTransientPackage(), UTOptionalFillByGetReturnsStoredValueUObjectHost::StaticClass(), FName("FillByGetReturnsStoredValue_0"), true));
}
/** @end */
