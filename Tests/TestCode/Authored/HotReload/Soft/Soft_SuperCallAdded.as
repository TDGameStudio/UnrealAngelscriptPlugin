/**
 * @version v1
 * @summary HotReload evolution tree for Soft_SuperCallAdded.
 * @topic HotReload
 * @topic Soft
 */
/**
 * @begin v1-initial
 * @summary Initial baseline version for Soft_SuperCallAdded.
 * @topic HotReload
 */
class AHR_12_Soft_SuperCallAd : AActor
{
	UPROPERTY()
	int32 VersionTag = 12;
	UFUNCTION()
	int32 Compute(int32 X) const { return X + VersionTag; }
}
/** @end */
/**
 * @begin v2-evolved
 * @parent v1-initial
 * @summary First reload evolution for Soft_SuperCallAdded.
 * @topic HotReload
 */
class AHR_12_Soft_SuperCallAd : AActor
{
	UPROPERTY()
	int32 VersionTag = 112;
	UPROPERTY()
	int32 AddedField = 212;
	UFUNCTION()
	int32 Compute(int32 X) const { return X * 2 + VersionTag + AddedField; }
}
/** @end */
/**
 * @begin v3-final
 * @parent v2-evolved
 * @summary Second reload evolution for Soft_SuperCallAdded.
 * @topic HotReload
 */
class AHR_12_Soft_SuperCallAd : AActor
{
	UPROPERTY()
	int32 VersionTag = 312;
	UPROPERTY()
	int32 AddedField = 412;
	UPROPERTY()
	bool bReloaded = true;
	UFUNCTION()
	int32 Compute(int32 X) const { return bReloaded ? (X * 3 + VersionTag) : AddedField; }
}
/** @end */
/**
 * @begin v2-alt-branch
 * @parent v1-initial
 * @summary Alternate rollback recovery branch for Soft_SuperCallAdded.
 * @topic HotReload
 */
// Intentional rollback branch for Soft_SuperCallAdded
class AHR_12_Soft_SuperCallAd : AActor
{
	UPROPERTY()
	int32 VersionTag = 12;
	UFUNCTION()
	int32 Compute(int32 X) const { return X + VersionTag + 1; }
}
/** @end */
