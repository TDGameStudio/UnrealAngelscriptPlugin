/**
 * @summary HotReload VersionPair Version_01. GetValue returns 1.
 * @topic HotReload, GameHost, Positive
 */

/**
 * @begin root
 * @summary HotReload VersionPair Version_01. GetValue returns 1.
 */
UCLASS()
class UPostReloadModeTarget : UObject
{
	/** Returns the value. */
	UFUNCTION()
	int GetValue()
	{
		int Result = 1;
		UE_LOGFMT(HotReloadEventTests, Log, "PostReloadMode V1 GetValue Result={}", Result);
		return Result;
	}
}
/** @end */

/**
 * @begin version-02
 * @parent root
 * @summary HotReload VersionPair Version_02. Soft body GetValue 2.
 */
UCLASS()
class UPostReloadModeTarget : UObject
{
	/** Returns the value. */
	UFUNCTION()
	int GetValue()
	{
		int Result = 2;
		UE_LOGFMT(HotReloadEventTests, Log, "PostReloadMode V2 GetValue Result={}", Result);
		return Result;
	}
}
/** @end */

/**
 * @begin version-03
 * @parent version-02
 * @summary HotReload VersionPair Version_03. Structural Epoch property, GetValue returns Epoch.
 */
UCLASS()
class UPostReloadModeTarget : UObject
{
	UPROPERTY()
	int Epoch = 3;

	/** Returns the value. */
	UFUNCTION()
	int GetValue()
	{
		UE_LOGFMT(HotReloadEventTests, Log, "PostReloadMode V3 GetValue Epoch={}", Epoch);
		return Epoch;
	}
}
/** @end */
