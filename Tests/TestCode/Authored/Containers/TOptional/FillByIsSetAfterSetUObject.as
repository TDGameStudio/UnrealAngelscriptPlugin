/**
 * @version v1
 * @summary An & TOptional<UObject> is marked set by Set of a NewObject handle.
 * @topic Containers
 *
 * FillByIsSetAfterSetUObject
 */
/**
 * @begin FillByIsSetAfterSetUObject
 * @summary An & TOptional<UObject> is marked set by Set of a NewObject handle.
 * @topic Containers
 */
UCLASS()
class UTOptionalFillByIsSetAfterSetUObjectHost : UObject
{
}

void FillByIsSetAfterSetUObject(TOptional<UObject>& Result)
{
	Result.Set(NewObject(GetTransientPackage(), UTOptionalFillByIsSetAfterSetUObjectHost::StaticClass(), FName("FillByIsSetAfterSet_0"), true));
}
/** @end */
