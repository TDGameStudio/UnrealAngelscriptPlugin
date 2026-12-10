/**
 * @summary Nested TArray<TArray<int>> as a UPROPERTY is rejected.
 * @topic Containers, TArray, GameTest, CompileFail
 */

/**
 * @begin NestedProperty
 * @summary Nested TArray<TArray<int>> as a UPROPERTY is rejected.
 */
UCLASS()
class UTArrayNestedPropertyReject : UObject
{
	UPROPERTY()
	TArray<TArray<int>> Matrix;
}
/** @end */
