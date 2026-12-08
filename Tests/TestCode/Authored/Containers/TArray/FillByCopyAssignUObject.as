/**
 * @version v1
 * @summary An & TArray<UObject> is filled by assigning a local source array.
 * @topic Containers
 *
 * FillByCopyAssignUObject
 */
/**
 * @begin FillByCopyAssignUObject
 * @summary An & TArray<UObject> is filled by assigning a local source array.
 * @topic Containers
 */
UCLASS()
class UTArrayFillByCopyAssignUObjectHost : UObject
{
}

void FillByCopyAssignUObject(TArray<UObject>& Result)
{
	TArray<UObject> Source;
	Source.Add(NewObject(GetTransientPackage(), UTArrayFillByCopyAssignUObjectHost::StaticClass(), FName("FillByCopyAssign_0"), true));
	Source.Add(NewObject(GetTransientPackage(), UTArrayFillByCopyAssignUObjectHost::StaticClass(), FName("FillByCopyAssign_1"), true));
	Result = Source;
}
/** @end */
