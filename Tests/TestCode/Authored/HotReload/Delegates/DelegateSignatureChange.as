/**
 * @summary HotReload VersionPair Before. FReloadAnalysisSignal(int Value) on carrier.
 * @topic HotReload, GameHost, Positive
 */

/**
 * @begin root
 * @summary HotReload VersionPair Before. FReloadAnalysisSignal(int Value) on carrier.
 */
/** Delegate FReloadAnalysisSignal: carries (int Value) for this reload scenario. */
delegate void FReloadAnalysisSignal(int Value);

UCLASS()
class UReloadDelegateAnalysisCarrier : UObject
{
	UPROPERTY()
	FReloadAnalysisSignal Signal;
}
/** @end */

/**
 * @begin after
 * @parent root
 * @summary HotReload VersionPair After. Delegate gains Tag parameter.
 */
/** Delegate FReloadAnalysisSignal: carries (int Value, int Tag) for this reload scenario. */
delegate void FReloadAnalysisSignal(int Value, int Tag);

UCLASS()
class UReloadDelegateAnalysisCarrier : UObject
{
	UPROPERTY()
	FReloadAnalysisSignal Signal;
}
/** @end */
