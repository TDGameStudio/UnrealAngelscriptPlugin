/**
 * @summary HotReload VersionPair Before. Warmup carrier so initial compile is finished.
 * @topic HotReload, GameHost, Positive
 */

/**
 * @begin root
 * @summary HotReload VersionPair Before. Warmup carrier so initial compile is finished.
 */
UCLASS()
class UEnumCreatedWarmupCarrier : UObject
{
	UPROPERTY()
	int Revision = 1;
}
/** @end */

/**
 * @begin after
 * @parent root
 * @summary HotReload VersionPair After. First compile of EHotReloadCreatedState (not a warmup reload).
 */
UENUM(BlueprintType)
enum class EHotReloadCreatedState : uint8
{
	Alpha,
	Beta
}

/** Runs the created enum probe path and returns the observed result. */
int RunCreatedEnumProbe()
{
	EHotReloadCreatedState State = EHotReloadCreatedState::Beta;
	int Result = State == EHotReloadCreatedState::Beta ? 2 : 0;
	UE_LOGFMT(HotReloadEnumDelegateTests, Log, "Created V1 RunCreatedEnumProbe State=Beta Result={}", Result);
	return Result;
}
/** @end */
