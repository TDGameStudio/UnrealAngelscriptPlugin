/**
 * @summary HotReload VersionPair Before. Literal asset full-reload V1.
 * @topic HotReload, GameHost, Positive
 */

/**
 * @begin root
 * @summary HotReload VersionPair Before. Literal asset full-reload V1.
 */
// Retained across full reload broadcast: canonical asset name ReloadExampleAsset and package identity of the replacement pair.
// Replaced in After: ULiteralReloadAsset gains ExtraValue=2; generated class object is new (CLASS_NewerVersionExists on the old class).
// FixtureIsolated. V1 must not expose ExtraValue.

UCLASS()
class ULiteralReloadAsset : UObject
{
}

UCLASS()
class UReloadExampleAssetHolder : UObject
{
	UPROPERTY()
	TSoftObjectPtr<ULiteralReloadAsset> ReloadExampleAsset;
}
/** @end */

/**
 * @begin after
 * @parent root
 * @summary HotReload VersionPair After. Literal asset full-reload V2.
 */
UCLASS()
class ULiteralReloadAsset : UObject
{
	UPROPERTY()
	int ExtraValue = 2;
}

UCLASS()
class UReloadExampleAssetHolder : UObject
{
	UPROPERTY()
	TSoftObjectPtr<ULiteralReloadAsset> ReloadExampleAsset;
}
/** @end */
