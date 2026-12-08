/**
 * @version v1
 * @summary An & TSet<UObject> is filled so Num becomes 2.
 * @topic Containers
 *
 * FillByNumCountsElementsUObject
 */
/**
 * @begin FillByNumCountsElementsUObject
 * @summary An & TSet<UObject> is filled so Num becomes 2.
 * @topic Containers
 */
UCLASS()
class UTSetFillByNumCountsElementsUObjectHost : UObject
{
}

void FillByNumCountsElementsUObject(TSet<UObject>& Result)
{
	UObject First = NewObject(GetTransientPackage(), UTSetFillByNumCountsElementsUObjectHost::StaticClass(), FName("FillByNumCountsElements_0"), true);
	UObject Second = NewObject(GetTransientPackage(), UTSetFillByNumCountsElementsUObjectHost::StaticClass(), FName("FillByNumCountsElements_1"), true);
	Result.Add(First);
	Result.Add(Second);
	Result.Add(First);
}
/** @end */
