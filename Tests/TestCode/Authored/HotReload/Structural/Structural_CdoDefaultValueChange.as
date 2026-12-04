/**
 * @version v1
 * @summary HotReload evolution tree for Structural_CdoDefaultValueChange.
 * @topic HotReload
 * @topic Structural
 */
/**
 * @begin v1-initial
 * @summary Initial baseline version for Structural_CdoDefaultValueChange.
 * @topic HotReload
 */
class AHR_52_Structural_CdoDe : AActor
{
	UPROPERTY()
	int32 VersionTag = 52;
	UFUNCTION()
	int32 Compute(int32 X) const { return X + VersionTag; }
}
/** @end */
/**
 * @begin v2-evolved
 * @parent v1-initial
 * @summary First reload evolution for Structural_CdoDefaultValueChange.
 * @topic HotReload
 */
class AHR_52_Structural_CdoDe : AActor
{
	UPROPERTY()
	int32 VersionTag = 152;
	UPROPERTY()
	int32 AddedField = 252;
	UFUNCTION()
	int32 Compute(int32 X) const { return X * 2 + VersionTag + AddedField; }
}
/** @end */
/**
 * @begin v3-final
 * @parent v2-evolved
 * @summary Second reload evolution for Structural_CdoDefaultValueChange.
 * @topic HotReload
 */
class AHR_52_Structural_CdoDe : AActor
{
	UPROPERTY()
	int32 VersionTag = 352;
	UPROPERTY()
	int32 AddedField = 452;
	UPROPERTY()
	bool bReloaded = true;
	UFUNCTION()
	int32 Compute(int32 X) const { return bReloaded ? (X * 3 + VersionTag) : AddedField; }
}
/** @end */
/**
 * @begin v2-alt-branch
 * @parent v1-initial
 * @summary Alternate rollback recovery branch for Structural_CdoDefaultValueChange.
 * @topic HotReload
 */
// Intentional rollback branch for Structural_CdoDefaultValueChange
class AHR_52_Structural_CdoDe : AActor
{
	UPROPERTY()
	int32 VersionTag = 52;
	UFUNCTION()
	int32 Compute(int32 X) const { return X + VersionTag + 1; }
}
/** @end */
