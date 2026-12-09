/**
 * @summary HotReload VersionPair Version_01. Provider module SharedValue 11.
 * @topic HotReload, GameHost, Positive, MultiModule
 */

/**
 * @begin root
 * @summary HotReload VersionPair Version_01. Provider module SharedValue 11.
 */
/** SharedValue: exercises the shared value behaviour. */
int SharedValue()
{
	return 11;
}
/** @end */

/**
 * @begin version-02
 * @parent root
 * @summary HotReload VersionPair Version_02. Provider body-only soft reload.
 */
/** SharedValue: exercises the shared value behaviour. */
int SharedValue()
{
	return 29;
}
/** @end */

/**
 * @begin version-03
 * @summary HotReload VersionPair Version_03. Consumer import of provider SharedValue.
 */
/** Callable: import int SharedValue() from "HotReload.Dependency.HotReloadDependenc */
import int SharedValue() from "HotReload.Dependency.HotReloadDependencyProvider";

/** Script entry point: runs the probe and returns its result. */
int Entry()
{
	return SharedValue();
}
/** @end */
