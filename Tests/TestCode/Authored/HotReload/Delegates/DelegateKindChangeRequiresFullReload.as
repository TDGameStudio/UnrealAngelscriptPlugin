/**
 * @summary HotReload VersionPair Before. Unicast delegate Signal property.
 * @topic HotReload, GameHost, Positive
 */

/**
 * @begin root
 * @summary HotReload VersionPair Before. Unicast delegate Signal property.
 */
/** Delegate FHotReloadChangeClassificationDelegateKindSignal: carries (int Value) for this reload scenario. */
DECLARE_DYNAMIC_DELEGATE_OneParam(FHotReloadChangeClassificationDelegateKindSignal, int, Value);

UCLASS()
class UHotReloadChangeClassificationDelegateKindTarget : UObject
{
	UPROPERTY()
	FHotReloadChangeClassificationDelegateKindSignal Signal;
}
/** @end */

/**
 * @begin after
 * @parent root
 * @summary HotReload VersionPair After. Same name as multicast event.
 */
/** Event FHotReloadChangeClassificationDelegateKindSignal: carries (int Value) for this reload scenario. */
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FHotReloadChangeClassificationDelegateKindSignal, int, Value);

UCLASS()
class UHotReloadChangeClassificationDelegateKindTarget : UObject
{
	UPROPERTY()
	FHotReloadChangeClassificationDelegateKindSignal Signal;
}
/** @end */
