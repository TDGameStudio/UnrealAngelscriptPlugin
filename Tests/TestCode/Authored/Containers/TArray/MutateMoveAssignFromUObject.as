/**
 * @version v1
 * @summary An & TArray<UObject> is replaced by MoveAssignFrom.
 * @topic Containers
 *
 * MutateMoveAssignFromUObject
 */
/**
 * @begin MutateMoveAssignFromUObject
 * @summary An & TArray<UObject> is replaced by MoveAssignFrom.
 * @topic Containers
 */
UCLASS()
class UTArrayMutateMoveAssignFromUObjectHost : UObject
{
}

void MutateMoveAssignFromUObject(TArray<UObject>& Values)
{
	TArray<UObject> Source;
	Source.Add(NewObject(GetTransientPackage(), UTArrayMutateMoveAssignFromUObjectHost::StaticClass(), FName("MutateMoveAssignFrom_0"), true));
	Source.Add(NewObject(GetTransientPackage(), UTArrayMutateMoveAssignFromUObjectHost::StaticClass(), FName("MutateMoveAssignFrom_1"), true));
	Values.MoveAssignFrom(Source);
}
/** @end */
