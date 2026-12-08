/**
 * @version v1
 * @summary An & TSet<UObject> receives Append of another set.
 * @topic Containers
 *
 * MutateAppendOtherSetUObject
 */
/**
 * @begin MutateAppendOtherSetUObject
 * @summary An & TSet<UObject> receives Append of another set.
 * @topic Containers
 */
UCLASS()
class UTSetMutateAppendOtherSetUObjectHost : UObject
{
}

void MutateAppendOtherSetUObject(TSet<UObject>& Values)
{
	TSet<UObject> Other;
	Other.Add(NewObject(GetTransientPackage(), UTSetMutateAppendOtherSetUObjectHost::StaticClass(), FName("MutateAppendOtherSet_0"), true));
	Other.Add(NewObject(GetTransientPackage(), UTSetMutateAppendOtherSetUObjectHost::StaticClass(), FName("MutateAppendOtherSet_1"), true));
	Values.Append(Other);
}
/** @end */
