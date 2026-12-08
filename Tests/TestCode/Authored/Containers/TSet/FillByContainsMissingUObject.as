/**
 * @version v1
 * @summary An & TSet<UObject> is filled so Contains can miss an absent handle.
 * @topic Containers
 *
 * FillByContainsMissingUObject
 */
/**
 * @begin FillByContainsMissingUObject
 * @summary An & TSet<UObject> is filled so Contains can miss an absent handle.
 * @topic Containers
 */
UCLASS()
class UTSetFillByContainsMissingUObjectHost : UObject
{
}

void FillByContainsMissingUObject(TSet<UObject>& Result)
{
	Result.Add(NewObject(GetTransientPackage(), UTSetFillByContainsMissingUObjectHost::StaticClass(), FName("FillByContainsMissing_0"), true));
}
/** @end */
