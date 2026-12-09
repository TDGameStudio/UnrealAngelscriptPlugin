/**
 * @summary HotReload VersionPair Before. SumWithDefault(int Value = 1).
 * @topic HotReload, GameHost, Positive
 */

/**
 * @begin root
 * @summary HotReload VersionPair Before. SumWithDefault(int Value = 1).
 */
UCLASS()
class UHotReloadChangeClassificationFunctionDefaultTarget : UObject
{
	/** SumWithDefault: exercises the sum with default behaviour. */
	UFUNCTION()
	int SumWithDefault(int Value = 1)
	{
		return Value;
	}
}
/** @end */

/**
 * @begin after
 * @parent root
 * @summary HotReload VersionPair After. SumWithDefault default argument is 2.
 */
UCLASS()
class UHotReloadChangeClassificationFunctionDefaultTarget : UObject
{
	/** SumWithDefault: exercises the sum with default behaviour. */
	UFUNCTION()
	int SumWithDefault(int Value = 2)
	{
		return Value;
	}
}
/** @end */
