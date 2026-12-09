/**
 * @summary Nested TSet of TSet of TSet as a UPROPERTY is rejected.
 * @topic Containers, TSet, GameHost, CompileFail
 */

/**
 * @begin NestedPropertyDeep
 * @summary Nested TSet of TSet of TSet as a UPROPERTY is rejected.
 */
UCLASS()
class UTSetNestedPropertyDeepReject : UObject
{
	UPROPERTY()
	TSet<TSet<TSet<int>>> Nested;
}
/** @end */
