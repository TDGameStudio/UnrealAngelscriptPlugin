/**
 * @summary HotReload VersionPair Before. Open editor Level Blueprint soft parent V1.
 * @topic HotReload, GameHost, Positive
 */

/**
 * @begin root
 * @summary HotReload VersionPair Before. Open editor Level Blueprint soft parent V1.
 */
// Retained after soft reload: AHotReloadLevelBlueprintSoftParent UClass, open Level Blueprint child, LevelScriptActor instance.
// Replaced: GetValue 11 -> 22 in After.
// FixtureIsolated. C++ InvokeGetValue baseline is 11.

UCLASS(Blueprintable, NotPlaceable)
class AHotReloadLevelBlueprintSoftParent : ALevelScriptActor
{
	/** Returns the value. */
	UFUNCTION()
	int GetValue()
	{
		return 11;
	}
}
/** @end */

/**
 * @begin after
 * @parent root
 * @summary HotReload VersionPair After. Open editor Level Blueprint soft parent V2.
 */
UCLASS(Blueprintable, NotPlaceable)
class AHotReloadLevelBlueprintSoftParent : ALevelScriptActor
{
	/** Returns the value. */
	UFUNCTION()
	int GetValue()
	{
		return 22;
	}
}
/** @end */
