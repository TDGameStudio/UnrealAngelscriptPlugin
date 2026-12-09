/**
 * @summary HotReload VersionPair Before. GetValue and GetRemovedValue both present.
 * @topic HotReload, GameHost, Positive
 */

/**
 * @begin root
 * @summary HotReload VersionPair Before. GetValue and GetRemovedValue both present.
 */
UCLASS()
class UHotReloadChangeClassificationFunctionRemovedTarget : UObject
{
	/** Returns the value. */
	UFUNCTION()
	int GetValue()
	{
		return 1;
	}

	/** Returns the removed value. */
	UFUNCTION()
	int GetRemovedValue()
	{
		return 2;
	}
}
/** @end */

/**
 * @begin after
 * @parent root
 * @summary HotReload VersionPair After. GetRemovedValue is gone.
 */
UCLASS()
class UHotReloadChangeClassificationFunctionRemovedTarget : UObject
{
	/** Returns the value. */
	UFUNCTION()
	int GetValue()
	{
		return 1;
	}
}
/** @end */
