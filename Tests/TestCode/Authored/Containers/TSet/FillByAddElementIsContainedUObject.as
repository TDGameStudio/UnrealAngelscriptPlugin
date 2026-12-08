/**
 * @version v1
 * @summary An & TSet<UObject> is filled by Add of three NewObject handles.
 * @topic Containers
 *
 * FillByAddElementIsContainedUObject
 */
/**
 * @begin FillByAddElementIsContainedUObject
 * @summary An & TSet<UObject> is filled by Add of three NewObject handles.
 * @topic Containers
 */
UCLASS()
class UTSetFillByAddElementIsContainedUObjectHost : UObject
{
}

void FillByAddElementIsContainedUObject(TSet<UObject>& Result)
{
	Result.Add(NewObject(GetTransientPackage(), UTSetFillByAddElementIsContainedUObjectHost::StaticClass(), FName("FillByAddElementIsContained_0"), true));
	Result.Add(NewObject(GetTransientPackage(), UTSetFillByAddElementIsContainedUObjectHost::StaticClass(), FName("FillByAddElementIsContained_1"), true));
	Result.Add(NewObject(GetTransientPackage(), UTSetFillByAddElementIsContainedUObjectHost::StaticClass(), FName("FillByAddElementIsContained_2"), true));
}
/** @end */
