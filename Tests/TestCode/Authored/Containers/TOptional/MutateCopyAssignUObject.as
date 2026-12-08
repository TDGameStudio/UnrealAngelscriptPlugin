/**
 * @version v1
 * @summary An & TOptional<UObject> is overwritten by copy assignment.
 * @topic Containers
 *
 * MutateCopyAssignUObject
 */
/**
 * @begin MutateCopyAssignUObject
 * @summary An & TOptional<UObject> is overwritten by copy assignment.
 * @topic Containers
 */
UCLASS()
class UTOptionalMutateCopyAssignUObjectHost : UObject
{
}

void MutateCopyAssignUObject(TOptional<UObject>& Value)
{
	TOptional<UObject> Other;
	Other.Set(NewObject(GetTransientPackage(), UTOptionalMutateCopyAssignUObjectHost::StaticClass(), FName("MutateCopyAssign_Replace"), true));
	Value = Other;
}
/** @end */
