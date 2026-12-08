/**
 * @version v1
 * @summary An & TSet<UObject> is filled by Append of another set.
 * @topic Containers
 *
 * FillByAppendOtherSetUObject
 */
/**
 * @begin FillByAppendOtherSetUObject
 * @summary An & TSet<UObject> is filled by Append of another set.
 * @topic Containers
 */
UCLASS()
class UTSetFillByAppendOtherSetUObjectHost : UObject
{
}

void FillByAppendOtherSetUObject(TSet<UObject>& Result)
{
	Result.Add(NewObject(GetTransientPackage(), UTSetFillByAppendOtherSetUObjectHost::StaticClass(), FName("FillByAppendOtherSet_0"), true));
	TSet<UObject> Other;
	Other.Add(NewObject(GetTransientPackage(), UTSetFillByAppendOtherSetUObjectHost::StaticClass(), FName("FillByAppendOtherSet_1"), true));
	Other.Add(NewObject(GetTransientPackage(), UTSetFillByAppendOtherSetUObjectHost::StaticClass(), FName("FillByAppendOtherSet_2"), true));
	Result.Append(Other);
}
/** @end */
