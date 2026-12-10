/**
 * @summary Nested TSet<TSet<int>> as a UPROPERTY is rejected.
 * @topic Containers, TSet, GameTest, CompileFail
 */

/**
 * @begin NestedProperty
 * @summary Nested TSet<TSet<int>> as a UPROPERTY is rejected.
 */
UCLASS()
class UTSetNestedPropertyReject : UObject
{
	UPROPERTY()
	TSet<TSet<int>> Nested;
}
/** @end */
