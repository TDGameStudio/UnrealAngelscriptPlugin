/**
 * @summary Nested TArray of TMap as a UPROPERTY is rejected.
 * @topic Containers, TArray, GameHost, CompileFail
 */

/**
 * @begin OfMapsProperty
 * @summary Nested TArray of TMap as a UPROPERTY is rejected.
 */
UCLASS()
class UTArrayOfMapsPropertyReject : UObject
{
	UPROPERTY()
	TArray<TMap<int, FString>> Rows;
}
/** @end */
