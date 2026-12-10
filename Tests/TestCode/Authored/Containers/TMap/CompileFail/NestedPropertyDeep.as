/**
 * @summary Nested TMap of TMap of TMap as a UPROPERTY is rejected.
 * @topic Containers, TMap, GameTest, CompileFail
 */

/**
 * @begin NestedPropertyDeep
 * @summary Nested TMap of TMap of TMap as a UPROPERTY is rejected.
 */
UCLASS()
class UTMapNestedPropertyDeepReject : UObject
{
	UPROPERTY()
	TMap<int, TMap<int, TMap<int, int>>> Nested;
}
/** @end */
