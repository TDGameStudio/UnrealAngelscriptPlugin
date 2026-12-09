/**
 * @summary HotReload VersionPair Before. Impact struct payload Value=1 only.
 * @topic HotReload, GameHost, Positive
 */

/**
 * @begin root
 * @summary HotReload VersionPair Before. Impact struct payload Value=1 only.
 */
USTRUCT()
struct FHotReloadBlueprintImpactPayload
{
	UPROPERTY()
	int Value = 1;
}
/** @end */

/**
 * @begin after
 * @parent root
 * @summary HotReload VersionPair After. Adds Bonus=2 on the impact struct.
 */
USTRUCT()
struct FHotReloadBlueprintImpactPayload
{
	UPROPERTY()
	int Value = 1;

	UPROPERTY()
	int Bonus = 2;
}
/** @end */
