/**
 * @summary HotReload VersionPair Before. BlueprintType enum Alpha, Beta.
 * @topic HotReload, GameHost, Positive
 */

/**
 * @begin root
 * @summary HotReload VersionPair Before. BlueprintType enum Alpha, Beta.
 */
UENUM(BlueprintType)
enum class EHotReloadBlueprintImpactState : uint8
{
	Alpha,
	Beta
}
/** @end */

/**
 * @begin after
 * @parent root
 * @summary HotReload VersionPair After. Adds Gamma enumerator.
 */
UENUM(BlueprintType)
enum class EHotReloadBlueprintImpactState : uint8
{
	Alpha,
	Beta,
	Gamma
}
/** @end */
