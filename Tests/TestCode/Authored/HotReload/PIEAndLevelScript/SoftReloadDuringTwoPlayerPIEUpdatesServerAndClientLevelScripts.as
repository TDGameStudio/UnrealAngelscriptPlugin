/**
 * @summary HotReload VersionPair Before. Two-player PIE soft LevelScript V1.
 * @topic HotReload, GameHost, Positive
 */

/**
 * @begin root
 * @summary HotReload VersionPair Before. Two-player PIE soft LevelScript V1.
 */
// Retained during PIE soft reload: GameMode class, LevelScript UClass identity, SetReplicates(false).
// Replaced: GetValue 100 -> 200 on both server and client LevelScripts.
// FixtureIsolated. C++ AssertServerAndClientGetValue baseline is 100.

UCLASS(Blueprintable)
class AHotReloadMultiplayerPIESoftGameMode : AGameModeBase
{
}

UCLASS(Blueprintable, NotPlaceable)
class AHotReloadMultiplayerPIESoftLevelScript : ALevelScriptActor
{
	AHotReloadMultiplayerPIESoftLevelScript()
	{
		SetReplicates(false);
	}

	/** Returns the value. */
	UFUNCTION()
	int GetValue()
	{
		return 100;
	}
}
/** @end */

/**
 * @begin after
 * @parent root
 * @summary HotReload VersionPair After. Two-player PIE soft LevelScript V2.
 */
UCLASS(Blueprintable)
class AHotReloadMultiplayerPIESoftGameMode : AGameModeBase
{
}

UCLASS(Blueprintable, NotPlaceable)
class AHotReloadMultiplayerPIESoftLevelScript : ALevelScriptActor
{
	AHotReloadMultiplayerPIESoftLevelScript()
	{
		SetReplicates(false);
	}

	/** Returns the value. */
	UFUNCTION()
	int GetValue()
	{
		return 200;
	}
}
/** @end */
