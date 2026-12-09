/**
 * @summary HotReload VersionPair Before. Echo(int FirstValue).
 * @topic HotReload, GameHost, Positive
 */

/**
 * @begin root
 * @summary HotReload VersionPair Before. Echo(int FirstValue).
 */
UCLASS()
class UHotReloadChangeClassificationFunctionArgumentNameTarget : UObject
{
	/** Echo: exercises the echo behaviour. */
	UFUNCTION()
	int Echo(int FirstValue)
	{
		return FirstValue;
	}
}
/** @end */

/**
 * @begin after
 * @parent root
 * @summary HotReload VersionPair After. Echo argument renamed SecondValue.
 */
UCLASS()
class UHotReloadChangeClassificationFunctionArgumentNameTarget : UObject
{
	/** Echo: exercises the echo behaviour. */
	UFUNCTION()
	int Echo(int SecondValue)
	{
		return SecondValue;
	}
}
/** @end */
