/**
 * @summary HotReload VersionPair Before. Alpha UMETA DisplayName Alpha.
 * @topic HotReload, GameHost, Positive
 */

/**
 * @begin root
 * @summary HotReload VersionPair Before. Alpha UMETA DisplayName Alpha.
 */
UENUM(BlueprintType)
enum class EHotReloadChangeClassificationEnumMetadataState : uint8
{
	Alpha UMETA(DisplayName="Alpha"),
	Beta
}

UCLASS()
class UHotReloadChangeClassificationEnumMetadataTarget : UObject
{
	UPROPERTY()
	EHotReloadChangeClassificationEnumMetadataState State;

	UHotReloadChangeClassificationEnumMetadataTarget()
	{
		State = EHotReloadChangeClassificationEnumMetadataState::Alpha;
	}
}
/** @end */

/**
 * @begin after
 * @parent root
 * @summary HotReload VersionPair After. Alpha UMETA DisplayName Alpha Reloaded.
 */
UENUM(BlueprintType)
enum class EHotReloadChangeClassificationEnumMetadataState : uint8
{
	Alpha UMETA(DisplayName="Alpha Reloaded"),
	Beta
}

UCLASS()
class UHotReloadChangeClassificationEnumMetadataTarget : UObject
{
	UPROPERTY()
	EHotReloadChangeClassificationEnumMetadataState State;

	UHotReloadChangeClassificationEnumMetadataTarget()
	{
		State = EHotReloadChangeClassificationEnumMetadataState::Alpha;
	}
}
/** @end */
