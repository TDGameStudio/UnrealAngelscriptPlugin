/**
 * @summary HotReload VersionPair Before. GetValue meta DisplayName Alpha.
 * @topic HotReload, GameHost, Positive
 */

/**
 * @begin root
 * @summary HotReload VersionPair Before. GetValue meta DisplayName Alpha.
 */
UCLASS()
class UHotReloadChangeClassificationFunctionMetadataTarget : UObject
{
	/** Returns the value. */
	UFUNCTION(meta=(DisplayName="Alpha"))
	int GetValue()
	{
		return 1;
	}
}
/** @end */

/**
 * @begin after
 * @parent root
 * @summary HotReload VersionPair After. GetValue DisplayName becomes Beta.
 */
UCLASS()
class UHotReloadChangeClassificationFunctionMetadataTarget : UObject
{
	/** Returns the value. */
	UFUNCTION(meta=(DisplayName="Beta"))
	int GetValue()
	{
		return 1;
	}
}
/** @end */
