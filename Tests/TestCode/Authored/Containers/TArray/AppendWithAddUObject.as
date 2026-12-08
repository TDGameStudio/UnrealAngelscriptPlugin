/**
 * @version v1
 * @summary An & TArray<UObject> keeps existing handles and Add appends one NewObject.
 * @topic Containers
 *
 * AppendWithAddUObject
 */
/**
 * @begin AppendWithAddUObject
 * @summary An & TArray<UObject> keeps existing handles and Add appends one NewObject.
 * @topic Containers
 */
UCLASS()
class UTArrayAppendWithAddUObjectHost : UObject
{
}

void AppendWithAddUObject(TArray<UObject>& Values)
{
	Values.Add(NewObject(GetTransientPackage(), UTArrayAppendWithAddUObjectHost::StaticClass(), FName("AppendWithAdd_Tail"), true));
}
/** @end */
