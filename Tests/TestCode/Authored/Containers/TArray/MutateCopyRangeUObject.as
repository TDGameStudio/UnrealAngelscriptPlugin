/**
 * @version v1
 * @summary An & TArray<UObject> is overwritten in place by Copy.
 * @topic Containers
 *
 * MutateCopyRangeUObject
 */
/**
 * @begin MutateCopyRangeUObject
 * @summary An & TArray<UObject> is overwritten in place by Copy.
 * @topic Containers
 */
UCLASS()
class UTArrayMutateCopyRangeUObjectHost : UObject
{
}

void MutateCopyRangeUObject(TArray<UObject>& Values)
{
	TArray<UObject> Source;
	Source.Add(NewObject(GetTransientPackage(), UTArrayMutateCopyRangeUObjectHost::StaticClass(), FName("MutateCopyRange_0"), true));
	Source.Add(NewObject(GetTransientPackage(), UTArrayMutateCopyRangeUObjectHost::StaticClass(), FName("MutateCopyRange_1"), true));
	Values.Copy(Source, 0, 2, 0);
}
/** @end */
