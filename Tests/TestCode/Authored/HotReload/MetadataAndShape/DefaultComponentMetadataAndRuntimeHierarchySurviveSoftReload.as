/**
 * @summary HotReload VersionPair Before. Default/override component hierarchy, GetVersion 1.
 * @topic HotReload, GameHost, Positive
 */

/**
 * @begin root
 * @summary HotReload VersionPair Before. Default/override component hierarchy, GetVersion 1.
 */
// Retained after soft reload: RootScene, Billboard attach, ReplacementBillboard override, class identity.
// Replaced in After: GetVersion body 1 -> 2. Oracle: two default entries, one override, GetVersion 1.
// FixtureIsolated. Load Before then After in recorded order.

UCLASS()
class UHotReloadComponentRootComponent : USceneComponent
{
}

UCLASS()
class UHotReloadComponentBillboardComponent : UBillboardComponent
{
}

UCLASS()
class UHotReloadComponentReplacementComponent : UHotReloadComponentBillboardComponent
{
}

UCLASS()
class AHotReloadComponentSoftBaseActor : AActor
{
	UPROPERTY(DefaultComponent, RootComponent)
	UHotReloadComponentRootComponent RootScene;

	UPROPERTY(DefaultComponent, Attach = RootScene)
	UHotReloadComponentBillboardComponent Billboard;
}

UCLASS()
class AHotReloadComponentSoftDerivedActor : AHotReloadComponentSoftBaseActor
{
	UPROPERTY(OverrideComponent = Billboard)
	UHotReloadComponentReplacementComponent ReplacementBillboard;

	/** Returns the version. */
	UFUNCTION()
	int GetVersion()
	{
		return 1;
	}
}
/** @end */

/**
 * @begin after
 * @parent root
 * @summary HotReload VersionPair After. Same component metadata, GetVersion 2.
 */
UCLASS()
class UHotReloadComponentRootComponent : USceneComponent
{
}

UCLASS()
class UHotReloadComponentBillboardComponent : UBillboardComponent
{
}

UCLASS()
class UHotReloadComponentReplacementComponent : UHotReloadComponentBillboardComponent
{
}

UCLASS()
class AHotReloadComponentSoftBaseActor : AActor
{
	UPROPERTY(DefaultComponent, RootComponent)
	UHotReloadComponentRootComponent RootScene;

	UPROPERTY(DefaultComponent, Attach = RootScene)
	UHotReloadComponentBillboardComponent Billboard;
}

UCLASS()
class AHotReloadComponentSoftDerivedActor : AHotReloadComponentSoftBaseActor
{
	UPROPERTY(OverrideComponent = Billboard)
	UHotReloadComponentReplacementComponent ReplacementBillboard;

	/** Returns the version. */
	UFUNCTION()
	int GetVersion()
	{
		return 2;
	}
}
/** @end */
