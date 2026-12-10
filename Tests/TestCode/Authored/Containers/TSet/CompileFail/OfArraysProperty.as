/**
 * @summary Nested TSet<TArray<int>> as a UPROPERTY is rejected.
 * @topic Containers, TSet, GameTest, CompileFail
 */

/**
 * @begin OfArraysProperty
 * @summary Nested TSet<TArray<int>> as a UPROPERTY is rejected.
 */
UCLASS()
class UTSetOfArraysPropertyReject : UObject
{
	UPROPERTY()
	TSet<TArray<int>> Nested;
}
/** @end */
