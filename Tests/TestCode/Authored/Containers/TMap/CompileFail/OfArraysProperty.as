/**
 * @summary TMap whose value is TArray as a UPROPERTY is rejected.
 * @topic Containers, TMap, GameHost, CompileFail
 */

/**
 * @begin OfArraysProperty
 * @summary TMap whose value is TArray as a UPROPERTY is rejected.
 */
UCLASS()
class UTMapOfArraysPropertyReject : UObject
{
	UPROPERTY()
	TMap<int, TArray<int>> Groups;
}
/** @end */
