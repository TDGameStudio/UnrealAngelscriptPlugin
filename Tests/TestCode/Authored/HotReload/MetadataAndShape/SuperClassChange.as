/**
 * @summary HotReload VersionPair Before. UReloadSuperTarget : UObject.
 * @topic HotReload, GameHost, Positive
 */

/**
 * @begin root
 * @summary HotReload VersionPair Before. UReloadSuperTarget : UObject.
 */
UCLASS()
class UReloadSuperTarget : UObject
{
}
/** @end */

/**
 * @begin after
 * @parent root
 * @summary HotReload VersionPair After. Super class becomes AActor.
 */
UCLASS()
class UReloadSuperTarget : AActor
{
}
/** @end */
