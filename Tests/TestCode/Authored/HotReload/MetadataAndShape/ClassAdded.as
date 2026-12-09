/**
 * @summary HotReload VersionPair Before. Only UExistingReloadTarget present.
 * @topic HotReload, GameHost, Positive
 */

/**
 * @begin root
 * @summary HotReload VersionPair Before. Only UExistingReloadTarget present.
 */
UCLASS()
class UExistingReloadTarget : UObject
{
}
/** @end */

/**
 * @begin after
 * @parent root
 * @summary HotReload VersionPair After. Adds UNewReloadTarget beside the existing class.
 */
UCLASS()
class UExistingReloadTarget : UObject
{
}

UCLASS()
class UNewReloadTarget : UObject
{
}
/** @end */
