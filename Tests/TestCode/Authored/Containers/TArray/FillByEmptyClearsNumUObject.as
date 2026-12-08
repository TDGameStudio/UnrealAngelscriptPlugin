/**
 * @version v1
 * @summary An & TArray<UObject> is filled then Empty clears Num.
 * @topic Containers
 *
 * FillByEmptyClearsNumUObject
 */
/**
 * @begin FillByEmptyClearsNumUObject
 * @summary An & TArray<UObject> is filled then Empty clears Num.
 * @topic Containers
 */
UCLASS()
class UTArrayFillByEmptyClearsNumUObjectHost : UObject
{
}

void FillByEmptyClearsNumUObject(TArray<UObject>& Result)
{
	Result.Add(NewObject(GetTransientPackage(), UTArrayFillByEmptyClearsNumUObjectHost::StaticClass(), FName("FillByEmpty_0"), true));
	Result.Add(NewObject(GetTransientPackage(), UTArrayFillByEmptyClearsNumUObjectHost::StaticClass(), FName("FillByEmpty_1"), true));
	Result.Add(NewObject(GetTransientPackage(), UTArrayFillByEmptyClearsNumUObjectHost::StaticClass(), FName("FillByEmpty_2"), true));
	Result.Empty();
}
/** @end */
