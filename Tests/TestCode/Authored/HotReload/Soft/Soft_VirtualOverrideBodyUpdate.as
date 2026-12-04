/**
 * @version v1
 * @summary HotReload evolution tree for Soft_VirtualOverrideBodyUpdate.
 * @topic HotReload
 * @topic Soft
 */
/**
 * @begin v1-initial
 * @summary Initial baseline version for Soft_VirtualOverrideBodyUpdate.
 * @topic HotReload
 */
class AHR_11_Soft_VirtualOver : AActor
{
	UPROPERTY()
	int32 VersionTag = 11;
	UFUNCTION()
	int32 Compute(int32 X) const { return X + VersionTag; }
}
/** @end */
/**
 * @begin v2-evolved
 * @parent v1-initial
 * @summary First reload evolution for Soft_VirtualOverrideBodyUpdate.
 * @topic HotReload
 */
class AHR_11_Soft_VirtualOver : AActor
{
	UPROPERTY()
	int32 VersionTag = 111;
	UPROPERTY()
	int32 AddedField = 211;
	UFUNCTION()
	int32 Compute(int32 X) const { return X * 2 + VersionTag + AddedField; }
}
/** @end */
/**
 * @begin v3-final
 * @parent v2-evolved
 * @summary Second reload evolution for Soft_VirtualOverrideBodyUpdate.
 * @topic HotReload
 */
class AHR_11_Soft_VirtualOver : AActor
{
	UPROPERTY()
	int32 VersionTag = 311;
	UPROPERTY()
	int32 AddedField = 411;
	UPROPERTY()
	bool bReloaded = true;
	UFUNCTION()
	int32 Compute(int32 X) const { return bReloaded ? (X * 3 + VersionTag) : AddedField; }
}
/** @end */
/**
 * @begin v2-alt-branch
 * @parent v1-initial
 * @summary Alternate rollback recovery branch for Soft_VirtualOverrideBodyUpdate.
 * @topic HotReload
 */
// Intentional rollback branch for Soft_VirtualOverrideBodyUpdate
class AHR_11_Soft_VirtualOver : AActor
{
	UPROPERTY()
	int32 VersionTag = 11;
	UFUNCTION()
	int32 Compute(int32 X) const { return X + VersionTag + 1; }
}
/** @end */
