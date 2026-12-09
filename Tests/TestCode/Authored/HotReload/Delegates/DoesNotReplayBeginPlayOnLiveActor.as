/**
 * @summary HotReload VersionPair Before. Live-actor lifecycle V1.
 * @topic HotReload, GameHost, Positive
 */

/**
 * @begin root
 * @summary HotReload VersionPair Before. Live-actor lifecycle V1.
 */
// Retained after soft reload: BeginPlayCount / PersistentCounter instance values; BeginPlay must not re-run on the live actor.
// Replaced in After: GetValue returns PersistentCounter+1 and V2 log text; BeginPlay log prefix V1 -> V2.
// FixtureIsolated. C++ oracle: BeginPlayCount stays 1, GetValue V1 is PersistentCounter.

UCLASS()
class AHotReloadLifecycleTarget : AActor
{
	UPROPERTY()
	int BeginPlayCount = 0;

	UPROPERTY()
	int PersistentCounter = 0;

	/** Blueprint begin-play override: binds the delegate and records the entry. */
	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
		BeginPlayCount += 1;
		UE_LOGFMT(HotReloadLifecycleTests, Log, "V1 BeginPlay Count={} PersistentCounter={}", BeginPlayCount, PersistentCounter);
	}

	/** Returns the value. */
	UFUNCTION()
	int GetValue()
	{
		UE_LOGFMT(HotReloadLifecycleTests, Log, "V1 GetValue PersistentCounter={}", PersistentCounter);
		return PersistentCounter;
	}
}
/** @end */

/**
 * @begin after
 * @parent root
 * @summary HotReload VersionPair After. Live-actor lifecycle V2.
 */
UCLASS()
class AHotReloadLifecycleTarget : AActor
{
	UPROPERTY()
	int BeginPlayCount = 0;

	UPROPERTY()
	int PersistentCounter = 0;

	/** Blueprint begin-play override: binds the delegate and records the entry. */
	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
		BeginPlayCount += 1;
		UE_LOGFMT(HotReloadLifecycleTests, Log, "V2 BeginPlay Count={} PersistentCounter={}", BeginPlayCount, PersistentCounter);
	}

	/** Returns the value. */
	UFUNCTION()
	int GetValue()
	{
		int Result = PersistentCounter + 1;
		UE_LOGFMT(HotReloadLifecycleTests, Log, "V2 GetValue PersistentCounter={} Result={}", PersistentCounter, Result);
		return Result;
	}
}
/** @end */
