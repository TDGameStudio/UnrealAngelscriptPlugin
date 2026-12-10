/**
 * @summary TMap whose value is TSet as a UPROPERTY is rejected.
 * @topic Containers, TMap, GameTest, CompileFail
 */

/**
 * @begin OfSetsProperty
 * @summary TMap whose value is TSet as a UPROPERTY is rejected.
 */
UCLASS()
class UTMapOfSetsPropertyReject : UObject
{
	UPROPERTY()
	TMap<int, TSet<int>> Groups;
}
/** @end */
