/**
 * @version v1
 * @summary An & TSet<UObject> is replaced by assigning a new set.
 * @topic Containers
 *
 * MutateCopyAssignUObject
 */
/**
 * @begin MutateCopyAssignUObject
 * @summary An & TSet<UObject> is replaced by assigning a new set.
 * @topic Containers
 */
UCLASS()
class UTSetMutateCopyAssignUObjectHost : UObject
{
}

void MutateCopyAssignUObject(TSet<UObject>& Values)
{
	TSet<UObject> Source;
	Source.Add(NewObject(GetTransientPackage(), UTSetMutateCopyAssignUObjectHost::StaticClass(), FName("MutateCopyAssign_0"), true));
	Source.Add(NewObject(GetTransientPackage(), UTSetMutateCopyAssignUObjectHost::StaticClass(), FName("MutateCopyAssign_1"), true));
	Values = Source;
}
/** @end */
