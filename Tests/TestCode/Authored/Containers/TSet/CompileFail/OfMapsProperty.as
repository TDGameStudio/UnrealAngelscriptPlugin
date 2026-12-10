/**
 * @summary Nested TSet<TMap<int, int>> as a UPROPERTY is rejected.
 * @topic Containers, TSet, GameTest, CompileFail
 */

/**
 * @begin OfMapsProperty
 * @summary Nested TSet<TMap<int, int>> as a UPROPERTY is rejected.
 */
UCLASS()
class UTSetOfMapsPropertyReject : UObject
{
	UPROPERTY()
	TSet<TMap<int, int>> Nested;
}
/** @end */
