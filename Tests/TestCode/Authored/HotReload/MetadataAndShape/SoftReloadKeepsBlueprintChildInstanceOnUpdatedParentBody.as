/**
 * @summary HotReload VersionPair Before. Soft-reload parent ExampleValue=30, GetValue returns 30.
 * @topic HotReload, GameHost, Positive
 */

/**
 * @begin root
 * @summary HotReload VersionPair Before. Soft-reload parent ExampleValue=30, GetValue returns 30.
 */
UCLASS()
class AHotReloadBlueprintChildSoftReloadParent : AActor
{
	UPROPERTY()
	int ExampleValue = 30;

	/** Returns the value. */
	UFUNCTION()
	int GetValue()
	{
		return ExampleValue;
	}
}
/** @end */

/**
 * @begin after
 * @parent root
 * @summary HotReload VersionPair After. Body-only GetValue = ExampleValue + 12.
 */
UCLASS()
class AHotReloadBlueprintChildSoftReloadParent : AActor
{
	UPROPERTY()
	int ExampleValue = 30;

	/** Returns the value. */
	UFUNCTION()
	int GetValue()
	{
		return ExampleValue + 12;
	}
}
/** @end */
