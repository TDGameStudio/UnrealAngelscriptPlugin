/**
 * @summary Verify script-authored UPrimaryDataAsset subclasses, primary asset ID resolution, and object duplication.
 * @topic Unreal, Assets, GameTest, UnrealApiBind, RuntimeTest
 */

/**
 * @begin primary-data-asset-subclass-and-duplication
 * @summary Verify a script UPrimaryDataAsset subclass exposes properties, returns a primary asset id, and duplicates cleanly.
 */
UCLASS()
class UAuthoredWeaponDataAsset : UPrimaryDataAsset
{
	UPROPERTY()
	FName WeaponCode = FName("DefaultRifle");

	UPROPERTY()
	int32 BaseDamage = 25;

	UPROPERTY()
	float32 FireInterval = 0.12f;
}

int VerifyGroup()
{
	UAuthoredWeaponDataAsset Asset = Cast<UAuthoredWeaponDataAsset>(
		NewObject(GetTransientPackage(), UAuthoredWeaponDataAsset::StaticClass(), FName("AuthoredRifleAsset"), true));
	if (Asset == nullptr)
	{
		return 1;
	}

	if (!Asset.IsA(UPrimaryDataAsset::StaticClass()) || !Asset.IsA(UDataAsset::StaticClass()))
	{
		return 2;
	}

	Asset.WeaponCode = FName("PlasmaCarbine");
	Asset.BaseDamage = 64;
	Asset.FireInterval = 0.08f;

	FPrimaryAssetType WeaponType(FName("AuthoredWeaponDataAsset"));
	FPrimaryAssetId ExpectedId(WeaponType, FName("AuthoredRifleAsset"));
	if (!ExpectedId.IsValid() || ExpectedId.PrimaryAssetType != WeaponType || ExpectedId.PrimaryAssetName != FName("AuthoredRifleAsset"))
	{
		return 3;
	}

	UAuthoredWeaponDataAsset Second = Cast<UAuthoredWeaponDataAsset>(
		NewObject(GetTransientPackage(), UAuthoredWeaponDataAsset::StaticClass(), FName("AuthoredRifleAssetSecond"), true));
	if (Second == nullptr || Second == Asset)
	{
		return 4;
	}

	if (Second.WeaponCode != FName("DefaultRifle") || Second.BaseDamage != 25 || FMath::Abs(Second.FireInterval - 0.12f) > 0.001f)
	{
		return 5;
	}

	if (Asset.WeaponCode != FName("PlasmaCarbine") || Asset.BaseDamage != 64 || FMath::Abs(Asset.FireInterval - 0.08f) > 0.001f)
	{
		return 6;
	}

	return 0;
}
/** @end */
