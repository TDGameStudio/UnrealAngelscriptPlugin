/**
 * @summary HotReload VersionPair Before. Last-good class before broken full reload.
 * @topic HotReload, GameHost
 */

/**
 * @begin root
 * @summary HotReload VersionPair Before. Last-good class before broken full reload.
 * @topic Positive
 */
// Retained after failed After: UClass identity; Value default 7; no PollutedValue.
// Replaced in After (rejected): Value=99; PollutedValue=13; GetMissingValue.
// Oracle Before: Value==7; PollutedValue absent.
// FixtureIsolated. Load Before then After in recorded order.

UCLASS()
class UFullReloadFailureTarget : UObject
{
	UPROPERTY()
	int Value;

	UFullReloadFailureTarget()
	{
		Value = 7;
	}
}
/** @end */

/**
 * @begin after
 * @parent root
 * @summary HotReload VersionPair After. Isolated compile-fail broken full reload.
 * @topic CompileFail
 */
// Retained last-good (Before): UClass identity; Value default 7; PollutedValue unpublished.
// Replaced shape (not published): Value=99; PollutedValue; GetMissingValue.
// Oracle: FullReload compile false; error reload result. Do not add declarations that would compile.
// FixtureIsolated. Load Before then After in recorded order.

UCLASS()
class UFullReloadFailureTarget : UObject
{
	UPROPERTY()
	int Value;

	UPROPERTY()
	int PollutedValue;

	UFullReloadFailureTarget()
	{
		Value = 99;
		PollutedValue = 13;
	}

	/** Returns the missing value. */
	UFUNCTION()
	MissingType GetMissingValue()
	{
		MissingType Value;
		return Value;
	}
}
/** @end */
