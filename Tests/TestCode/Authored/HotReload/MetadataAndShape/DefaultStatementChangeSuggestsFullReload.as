/**
 * @summary HotReload VersionPair Before. default Value = 1.
 * @topic HotReload, GameHost, Positive
 */

/**
 * @begin root
 * @summary HotReload VersionPair Before. default Value = 1.
 */
UCLASS()
class UHotReloadChangeClassificationDefaultStatementTarget : UObject
{
	UPROPERTY()
	int Value;

	UHotReloadChangeClassificationDefaultStatementTarget()
	{
		Value = 1;
	}
}
/** @end */

/**
 * @begin after
 * @parent root
 * @summary HotReload VersionPair After. default Value = 2.
 */
UCLASS()
class UHotReloadChangeClassificationDefaultStatementTarget : UObject
{
	UPROPERTY()
	int Value;

	UHotReloadChangeClassificationDefaultStatementTarget()
	{
		Value = 2;
	}
}
/** @end */
