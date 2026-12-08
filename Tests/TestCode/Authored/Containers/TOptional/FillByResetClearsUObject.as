/**
 * @version v1
 * @summary An & TOptional<UObject> is set then Reset back to unset.
 * @topic Containers
 *
 * FillByResetClearsUObject
 */
/**
 * @begin FillByResetClearsUObject
 * @summary An & TOptional<UObject> is set then Reset back to unset.
 * @topic Containers
 */
UCLASS()
class UTOptionalFillByResetClearsUObjectHost : UObject
{
}

void FillByResetClearsUObject(TOptional<UObject>& Result)
{
	Result.Set(NewObject(GetTransientPackage(), UTOptionalFillByResetClearsUObjectHost::StaticClass(), FName("FillByResetClears_0"), true));
	Result.Reset();
}
/** @end */
