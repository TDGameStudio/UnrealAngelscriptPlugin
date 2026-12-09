/**
 * @summary HotReload VersionPair Before. Survivor plus UReloadRemovedTarget.
 * @topic HotReload, GameHost, Positive
 */

/**
 * @begin root
 * @summary HotReload VersionPair Before. Survivor plus UReloadRemovedTarget.
 */
UCLASS()
class UReloadSurvivorTarget : UObject
{
}

UCLASS()
class UReloadRemovedTarget : UObject
{
}
/** @end */

/**
 * @begin after
 * @parent root
 * @summary HotReload VersionPair After. Only the survivor class remains.
 */
UCLASS()
class UReloadSurvivorTarget : UObject
{
}
/** @end */
