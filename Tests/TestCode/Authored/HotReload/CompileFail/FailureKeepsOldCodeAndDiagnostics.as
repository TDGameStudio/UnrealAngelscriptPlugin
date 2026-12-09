/**
 * @summary Failed soft reload must keep last-good code. Root GetValue returns 5; broken-type does not compile; live result stays 5.
 * @topic HotReload, GameHost
 */

/**
 * @begin root
 * @summary Last-good GetValue returns 5 before broken soft reload.
 * @topic Positive
 */
UCLASS()
class UHotReloadFailureKeepsOldCode : UObject
{
	UFUNCTION()
	int GetValue()
	{
		return 5;
	}
}
/** @end */

/**
 * @begin broken-type
 * @parent root
 * @summary Broken soft reload referencing MissingType fails compilation.
 * @topic CompileFail
 */
UCLASS()
class UHotReloadFailureKeepsOldCode : UObject
{
	UFUNCTION()
	MissingType GetValue()
	{
		MissingType Value;
		return Value;
	}
}
/** @end */
