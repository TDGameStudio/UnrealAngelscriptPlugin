/**
 * @version v1
 * @summary An & TOptional<UObject> is filled so GetValue can read it.
 * @topic Containers
 *
 * FillByGetValueReturnsStoredIntUObject
 */
/**
 * @begin FillByGetValueReturnsStoredIntUObject
 * @summary An & TOptional<UObject> is filled so GetValue can read it.
 * @topic Containers
 */
UCLASS()
class UTOptionalFillByGetValueReturnsStoredIntUObjectHost : UObject
{
}

void FillByGetValueReturnsStoredIntUObject(TOptional<UObject>& Result)
{
	Result.Set(NewObject(GetTransientPackage(), UTOptionalFillByGetValueReturnsStoredIntUObjectHost::StaticClass(), FName("FillByGetValueReturnsStoredInt_0"), true));
}
/** @end */
