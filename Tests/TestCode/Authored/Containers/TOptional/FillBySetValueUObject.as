/**
 * @version v1
 * @summary An & TOptional<UObject> is filled by Set of a NewObject handle.
 * @topic Containers
 *
 * FillBySetValueUObject
 */
/**
 * @begin FillBySetValueUObject
 * @summary An & TOptional<UObject> is filled by Set of a NewObject handle.
 * @topic Containers
 */
UCLASS()
class UTOptionalFillBySetValueUObjectHost : UObject
{
}

void FillBySetValueUObject(TOptional<UObject>& Result)
{
	Result.Set(NewObject(GetTransientPackage(), UTOptionalFillBySetValueUObjectHost::StaticClass(), FName("FillBySetValue_0"), true));
}
/** @end */
