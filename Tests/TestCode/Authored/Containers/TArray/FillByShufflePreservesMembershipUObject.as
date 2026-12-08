/**
 * @version v1
 * @summary An & TArray<UObject> is filled then Shuffle permutes handles.
 * @topic Containers
 *
 * FillByShufflePreservesMembershipUObject
 */
/**
 * @begin FillByShufflePreservesMembershipUObject
 * @summary An & TArray<UObject> is filled then Shuffle permutes handles.
 * @topic Containers
 */
UCLASS()
class UTArrayFillByShufflePreservesMembershipUObjectHost : UObject
{
}

void FillByShufflePreservesMembershipUObject(TArray<UObject>& Result)
{
	Result.Add(NewObject(GetTransientPackage(), UTArrayFillByShufflePreservesMembershipUObjectHost::StaticClass(), FName("FillByShuffle_0"), true));
	Result.Add(NewObject(GetTransientPackage(), UTArrayFillByShufflePreservesMembershipUObjectHost::StaticClass(), FName("FillByShuffle_1"), true));
	Result.Add(NewObject(GetTransientPackage(), UTArrayFillByShufflePreservesMembershipUObjectHost::StaticClass(), FName("FillByShuffle_2"), true));
	Result.Shuffle();
}
/** @end */
