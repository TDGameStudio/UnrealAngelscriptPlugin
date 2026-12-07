/**
 * @version v1
 * @summary Verify script-authored UPrimaryDataAsset subclasses, primary asset ID resolution, and object duplication.
 * @topic Unreal
 * @topic UnrealApiBind
 */
/**
 * @begin primary-data-asset-subclass-and-duplication
 * @summary Verify a script UPrimaryDataAsset subclass exposes properties, returns a primary asset id, and duplicates cleanly.
 */
UCLASS()
class UAuthoredWeaponDataAsset : UPrimaryDataAsset
{
	UPROPERTY()
	FName WeaponCode = n"DefaultRifle";

	UPROPERTY()
	int32 BaseDamage = 25;

	UPROPERTY()
	float32 FireInterval = 0.12f;
}

int VerifyGroup()
{
	UAuthoredWeaponDataAsset Asset = Cast<UAuthoredWeaponDataAsset>(
		NewObject(GetTransientPackage(), UAuthoredWeaponDataAsset::StaticClass(), n"AuthoredRifleAsset", true));
	if (Asset == nullptr)
	{
		return 1;
	}

	if (!Asset.IsA(UPrimaryDataAsset::StaticClass()) || !Asset.IsA(UDataAsset::StaticClass()))
	{
		return 2;
	}

	Asset.WeaponCode = n"PlasmaCarbine";
	Asset.BaseDamage = 64;
	Asset.FireInterval = 0.08f;

	FPrimaryAssetType WeaponType(n"AuthoredWeaponDataAsset");
	FPrimaryAssetId ExpectedId(WeaponType, n"AuthoredRifleAsset");
	if (!ExpectedId.IsValid() || ExpectedId.PrimaryAssetType != WeaponType || ExpectedId.PrimaryAssetName != n"AuthoredRifleAsset")
	{
		return 3;
	}

	UAuthoredWeaponDataAsset Second = Cast<UAuthoredWeaponDataAsset>(
		NewObject(GetTransientPackage(), UAuthoredWeaponDataAsset::StaticClass(), n"AuthoredRifleAssetSecond", true));
	if (Second == nullptr || Second == Asset)
	{
		return 4;
	}

	if (Second.WeaponCode != n"DefaultRifle" || Second.BaseDamage != 25 || FMath::Abs(Second.FireInterval - 0.12f) > 0.001f)
	{
		return 5;
	}

	if (Asset.WeaponCode != n"PlasmaCarbine" || Asset.BaseDamage != 64 || FMath::Abs(Asset.FireInterval - 0.08f) > 0.001f)
	{
		return 6;
	}

	return 0;
}
/** @end */
