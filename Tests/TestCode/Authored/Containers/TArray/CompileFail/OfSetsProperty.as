/**
 * @summary Nested TArray of TSet as a UPROPERTY is rejected.
 * @topic Containers, TArray, GameHost, CompileFail
 */

/**
 * @begin OfSetsProperty
 * @summary Nested TArray of TSet as a UPROPERTY is rejected.
 */
UCLASS()
class UTArrayOfSetsPropertyReject : UObject
{
	UPROPERTY()
	TArray<TSet<int>> Groups;
}
/** @end */
