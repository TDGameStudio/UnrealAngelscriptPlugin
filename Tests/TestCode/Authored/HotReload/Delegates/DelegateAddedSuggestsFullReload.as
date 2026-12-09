/**
 * @summary HotReload VersionPair Before. Class with GetValue only; no delegate type.
 * @topic HotReload, GameHost, Positive
 */

/**
 * @begin root
 * @summary HotReload VersionPair Before. Class with GetValue only; no delegate type.
 */
UCLASS()
class UHotReloadChangeClassificationDelegateAddedTarget : UObject
{
	/** Returns the value. */
	UFUNCTION()
	int GetValue()
	{
		return 1;
	}
}
/** @end */

/**
 * @begin after
 * @parent root
 * @summary HotReload VersionPair After. Adds unused delegate type at module scope.
 */
/** Delegate FHotReloadChangeClassificationAddedSignal: carries (int Value) for this reload scenario. */
DECLARE_DYNAMIC_DELEGATE_OneParam(FHotReloadChangeClassificationAddedSignal, int, Value);

UCLASS()
class UHotReloadChangeClassificationDelegateAddedTarget : UObject
{
	/** Returns the value. */
	UFUNCTION()
	int GetValue()
	{
		return 1;
	}
}
/** @end */
