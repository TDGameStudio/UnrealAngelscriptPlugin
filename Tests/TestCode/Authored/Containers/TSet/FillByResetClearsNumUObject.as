/**
 * @version v1
 * @summary An & TSet<UObject> is filled then Reset clears Num.
 * @topic Containers
 *
 * FillByResetClearsNumUObject
 */
/**
 * @begin FillByResetClearsNumUObject
 * @summary An & TSet<UObject> is filled then Reset clears Num.
 * @topic Containers
 */
UCLASS()
class UTSetFillByResetClearsNumUObjectHost : UObject
{
}

void FillByResetClearsNumUObject(TSet<UObject>& Result)
{
	Result.Add(NewObject(GetTransientPackage(), UTSetFillByResetClearsNumUObjectHost::StaticClass(), FName("FillByResetClearsNum_0"), true));
	Result.Add(NewObject(GetTransientPackage(), UTSetFillByResetClearsNumUObjectHost::StaticClass(), FName("FillByResetClearsNum_1"), true));
	Result.Reset();
}
/** @end */
