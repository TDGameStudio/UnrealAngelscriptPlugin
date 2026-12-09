/**
 * @summary HotReload VersionPair Version_01. Provider struct Value=1.
 * @topic HotReload, GameHost, Positive, MultiModule
 */

/**
 * @begin root
 * @summary HotReload VersionPair Version_01. Provider struct Value=1.
 */
USTRUCT()
struct FHotReloadDependencyPayload
{
	UPROPERTY()
	int Value = 1;
}
/** @end */

/**
 * @begin version-02
 * @summary HotReload VersionPair Version_02. Consumer ReadPayload Value only.
 */
import HotReload.Dependency.HotReloadDependencyProvider;

UCLASS()
class UHotReloadDependencyConsumer : UObject
{
	/** ReadPayload: exercises the read payload behaviour. */
	UFUNCTION()
	int ReadPayload(FHotReloadDependencyPayload Payload)
	{
		return Payload.Value;
	}
}
/** @end */

/**
 * @begin version-03
 * @parent root
 * @summary HotReload VersionPair Version_03. Provider struct gains Bonus=2.
 */
USTRUCT()
struct FHotReloadDependencyPayload
{
	UPROPERTY()
	int Value = 1;

	UPROPERTY()
	int Bonus = 2;
}
/** @end */

/**
 * @begin version-04
 * @parent version-02
 * @summary HotReload VersionPair Version_04. Consumer retargets to provider V2 struct.
 */
import HotReload.Dependency.HotReloadDependencyProvider;

UCLASS()
class UHotReloadDependencyConsumer : UObject
{
	/** ReadPayload: exercises the read payload behaviour. */
	UFUNCTION()
	int ReadPayload(FHotReloadDependencyPayload Payload)
	{
		return Payload.Value + Payload.Bonus;
	}
}
/** @end */
