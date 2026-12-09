/**
 * @summary HotReload VersionPair Before. Single-int FHotReloadSignal.
 * @topic HotReload, GameHost, Positive
 */

/**
 * @begin root
 * @summary HotReload VersionPair Before. Single-int FHotReloadSignal.
 */
// Retained after reload: FHotReloadSignal name, UHotReloadDelegateSignatureCarrier, Signal property.
// Replaced in After: extra const FString& Label parameter.
// Oracle: DelegateReloadCount 1; old vs new function identity. FixtureIsolated.

/** Delegate FHotReloadSignal: carries (int Value) for this reload scenario. */
DECLARE_DYNAMIC_DELEGATE_OneParam(FHotReloadSignal, int, Value);

UCLASS()
class UHotReloadDelegateSignatureCarrier : UObject
{
	UPROPERTY()
	FHotReloadSignal Signal;
}
/** @end */

/**
 * @begin after
 * @parent root
 * @summary HotReload VersionPair After. FHotReloadSignal gains Label.
 */
/** Delegate FHotReloadSignal: carries (int Value, const FString& Label) for this reload scenario. */
DECLARE_DYNAMIC_DELEGATE_TwoParams(FHotReloadSignal, int, Value, const FString&, Label);

UCLASS()
class UHotReloadDelegateSignatureCarrier : UObject
{
	UPROPERTY()
	FHotReloadSignal Signal;
}
/** @end */
