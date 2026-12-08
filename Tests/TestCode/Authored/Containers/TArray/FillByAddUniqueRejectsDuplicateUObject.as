/**
 * @version v1
 * @summary An & TArray<UObject> is filled by AddUnique including a skipped identity.
 * @topic Containers
 *
 * FillByAddUniqueRejectsDuplicateUObject
 */
/**
 * @begin FillByAddUniqueRejectsDuplicateUObject
 * @summary An & TArray<UObject> is filled by AddUnique including a skipped identity.
 * @topic Containers
 */
UCLASS()
class UTArrayFillByAddUniqueRejectsDuplicateUObjectHost : UObject
{
}

void FillByAddUniqueRejectsDuplicateUObject(TArray<UObject>& Result)
{
	UObject First = NewObject(GetTransientPackage(), UTArrayFillByAddUniqueRejectsDuplicateUObjectHost::StaticClass(), FName("FillByAddUnique_0"), true);
	UObject Second = NewObject(GetTransientPackage(), UTArrayFillByAddUniqueRejectsDuplicateUObjectHost::StaticClass(), FName("FillByAddUnique_1"), true);
	UObject Third = NewObject(GetTransientPackage(), UTArrayFillByAddUniqueRejectsDuplicateUObjectHost::StaticClass(), FName("FillByAddUnique_2"), true);
	Result.AddUnique(First);
	Result.AddUnique(Second);
	Result.AddUnique(First);
	Result.AddUnique(Third);
}
/** @end */
