/**
 * @version v1
 * @summary An & TOptional<UObject> is filled by copy assignment.
 * @topic Containers
 *
 * FillByCopyAssignUObject
 */
/**
 * @begin FillByCopyAssignUObject
 * @summary An & TOptional<UObject> is filled by copy assignment.
 * @topic Containers
 */
UCLASS()
class UTOptionalFillByCopyAssignUObjectHost : UObject
{
}

void FillByCopyAssignUObject(TOptional<UObject>& Result)
{
	TOptional<UObject> Source;
	Source.Set(NewObject(GetTransientPackage(), UTOptionalFillByCopyAssignUObjectHost::StaticClass(), FName("FillByCopyAssign_0"), true));
	Result = Source;
}
/** @end */
