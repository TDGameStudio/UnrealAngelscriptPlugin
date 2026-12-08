/**
 * @version v1
 * @summary An & TSet<UObject> receives Add of one more member.
 * @topic Containers
 *
 * MutateForEachElementUObject
 */
/**
 * @begin MutateForEachElementUObject
 * @summary An & TSet<UObject> receives Add of one more member.
 * @topic Containers
 */
UCLASS()
class UTSetMutateForEachElementUObjectHost : UObject
{
}

void MutateForEachElementUObject(TSet<UObject>& Values)
{
	Values.Add(NewObject(GetTransientPackage(), UTSetMutateForEachElementUObjectHost::StaticClass(), FName("MutateForEachElement_New"), true));
}
/** @end */
