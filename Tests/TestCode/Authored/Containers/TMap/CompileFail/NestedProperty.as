/**
 * @summary Nested TMap<int, TMap<int, int>> as a UPROPERTY is rejected.
 * @topic Containers, TMap, GameTest, CompileFail
 */

/**
 * @begin NestedProperty
 * @summary Nested TMap<int, TMap<int, int>> as a UPROPERTY is rejected.
 */
UCLASS()
class UTMapNestedPropertyReject : UObject
{
	UPROPERTY()
	TMap<int, TMap<int, int>> Nested;
}
/** @end */
