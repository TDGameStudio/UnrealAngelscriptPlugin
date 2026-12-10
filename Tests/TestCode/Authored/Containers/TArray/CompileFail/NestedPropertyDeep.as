/**
 * @summary Three-level nested TArray as a UPROPERTY is rejected.
 * @topic Containers, TArray, GameTest, CompileFail
 */

/**
 * @begin NestedPropertyDeep
 * @summary Three-level nested TArray as a UPROPERTY is rejected.
 */
UCLASS()
class UTArrayNestedPropertyDeepReject : UObject
{
	UPROPERTY()
	TArray<TArray<TArray<int>>> Matrix;
}
/** @end */
