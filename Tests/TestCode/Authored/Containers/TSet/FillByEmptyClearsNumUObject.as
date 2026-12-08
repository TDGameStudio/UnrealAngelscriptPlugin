/**
 * @version v1
 * @summary An & TSet<UObject> is filled then Empty clears Num.
 * @topic Containers
 *
 * FillByEmptyClearsNumUObject
 */
/**
 * @begin FillByEmptyClearsNumUObject
 * @summary An & TSet<UObject> is filled then Empty clears Num.
 * @topic Containers
 */
UCLASS()
class UTSetFillByEmptyClearsNumUObjectHost : UObject
{
}

void FillByEmptyClearsNumUObject(TSet<UObject>& Result)
{
	Result.Add(NewObject(GetTransientPackage(), UTSetFillByEmptyClearsNumUObjectHost::StaticClass(), FName("FillByEmptyClearsNum_0"), true));
	Result.Add(NewObject(GetTransientPackage(), UTSetFillByEmptyClearsNumUObjectHost::StaticClass(), FName("FillByEmptyClearsNum_1"), true));
	Result.Empty();
}
/** @end */
