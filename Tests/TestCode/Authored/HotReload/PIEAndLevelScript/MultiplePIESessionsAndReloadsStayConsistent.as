/**
 * @summary HotReload VersionPair Version_01. Multi-session PIE sequence V1.
 * @topic HotReload, GameHost, Positive
 */

/**
 * @begin root
 * @summary HotReload VersionPair Version_01. Multi-session PIE sequence V1.
 */
UCLASS(Blueprintable)
class AHotReloadPIESequenceGameMode : AGameModeBase
{
}

UCLASS(Blueprintable, NotPlaceable)
class AHotReloadPIESequenceLevelScript : ALevelScriptActor
{
	AHotReloadPIESequenceLevelScript()
	{
		SetReplicates(false);
	}

	/** Returns the value. */
	UFUNCTION()
	int GetValue()
	{
		return 1;
	}
}
/** @end */

/**
 * @begin version-02
 * @parent root
 * @summary HotReload VersionPair Version_02. Multi-session PIE sequence V2.
 */
UCLASS(Blueprintable)
class AHotReloadPIESequenceGameMode : AGameModeBase
{
}

UCLASS(Blueprintable, NotPlaceable)
class AHotReloadPIESequenceLevelScript : ALevelScriptActor
{
	AHotReloadPIESequenceLevelScript()
	{
		SetReplicates(false);
	}

	/** Returns the value. */
	UFUNCTION()
	int GetValue()
	{
		return 2;
	}
}
/** @end */

/**
 * @begin version-03
 * @parent version-02
 * @summary HotReload VersionPair Version_03. Multi-session PIE sequence V3.
 */
UCLASS(Blueprintable)
class AHotReloadPIESequenceGameMode : AGameModeBase
{
}

UCLASS(Blueprintable, NotPlaceable)
class AHotReloadPIESequenceLevelScript : ALevelScriptActor
{
	AHotReloadPIESequenceLevelScript()
	{
		SetReplicates(false);
	}

	/** Returns the value. */
	UFUNCTION()
	int GetValue()
	{
		return 3;
	}
}
/** @end */

/**
 * @begin version-04
 * @parent version-03
 * @summary HotReload VersionPair Version_04. Multi-session PIE sequence V4.
 */
UCLASS(Blueprintable)
class AHotReloadPIESequenceGameMode : AGameModeBase
{
}

UCLASS(Blueprintable, NotPlaceable)
class AHotReloadPIESequenceLevelScript : ALevelScriptActor
{
	AHotReloadPIESequenceLevelScript()
	{
		SetReplicates(false);
	}

	/** Returns the value. */
	UFUNCTION()
	int GetValue()
	{
		return 4;
	}
}
/** @end */
