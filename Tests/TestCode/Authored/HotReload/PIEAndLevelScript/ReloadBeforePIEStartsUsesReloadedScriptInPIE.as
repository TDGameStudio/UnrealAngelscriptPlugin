/**
 * @summary HotReload VersionPair Before. Pre-PIE soft LevelScript V1.
 * @topic HotReload, GameHost, Positive
 */

/**
 * @begin root
 * @summary HotReload VersionPair Before. Pre-PIE soft LevelScript V1.
 */
UCLASS(Blueprintable)
class AHotReloadPIEBeforeGameMode : AGameModeBase
{
}

UCLASS(Blueprintable, NotPlaceable)
class AHotReloadPIEBeforeLevelScript : ALevelScriptActor
{
	AHotReloadPIEBeforeLevelScript()
	{
		SetReplicates(false);
	}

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
 * @summary HotReload VersionPair After. Pre-PIE soft LevelScript V2.
 */
UCLASS(Blueprintable)
class AHotReloadPIEBeforeGameMode : AGameModeBase
{
}

UCLASS(Blueprintable, NotPlaceable)
class AHotReloadPIEBeforeLevelScript : ALevelScriptActor
{
	AHotReloadPIEBeforeLevelScript()
	{
		SetReplicates(false);
	}

	/** Returns the value. */
	UFUNCTION()
	int GetValue()
	{
		return 22;
	}
}
/** @end */
