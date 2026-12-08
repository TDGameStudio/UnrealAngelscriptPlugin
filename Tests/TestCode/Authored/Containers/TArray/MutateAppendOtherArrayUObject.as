/**
 * @version v1
 * @summary An & TArray<UObject> receives Append of NewObject handles.
 * @topic Containers
 *
 * MutateAppendOtherArrayUObject
 */
/**
 * @begin MutateAppendOtherArrayUObject
 * @summary An & TArray<UObject> receives Append of NewObject handles.
 * @topic Containers
 */
UCLASS()
class UTArrayMutateAppendOtherArrayUObjectHost : UObject
{
}

void MutateAppendOtherArrayUObject(TArray<UObject>& Values)
{
	TArray<UObject> Other;
	Other.Add(NewObject(GetTransientPackage(), UTArrayMutateAppendOtherArrayUObjectHost::StaticClass(), FName("MutateAppend_1"), true));
	Other.Add(NewObject(GetTransientPackage(), UTArrayMutateAppendOtherArrayUObjectHost::StaticClass(), FName("MutateAppend_2"), true));
	Values.Append(Other);
}
/** @end */
