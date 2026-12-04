/**
 * @version v1
 * @summary HotReload evolution tree for Rollback_FixAfterFailedReload.
 * @topic HotReload
 * @topic Rollback
 */
/**
 * @begin v1-initial
 * @summary Initial baseline version for Rollback_FixAfterFailedReload.
 * @topic HotReload
 */
class AHR_83_Rollback_FixAfte : AActor
{
	UPROPERTY()
	int32 VersionTag = 83;
	UFUNCTION()
	int32 Compute(int32 X) const { return X + VersionTag; }
}
/** @end */
/**
 * @begin v2-evolved
 * @parent v1-initial
 * @summary First reload evolution for Rollback_FixAfterFailedReload.
 * @topic HotReload
 */
class AHR_83_Rollback_FixAfte : AActor
{
	UPROPERTY()
	int32 VersionTag = 183;
	UPROPERTY()
	int32 AddedField = 283;
	UFUNCTION()
	int32 Compute(int32 X) const { return X * 2 + VersionTag + AddedField; }
}
/** @end */
/**
 * @begin v3-final
 * @parent v2-evolved
 * @summary Second reload evolution for Rollback_FixAfterFailedReload.
 * @topic HotReload
 */
class AHR_83_Rollback_FixAfte : AActor
{
	UPROPERTY()
	int32 VersionTag = 383;
	UPROPERTY()
	int32 AddedField = 483;
	UPROPERTY()
	bool bReloaded = true;
	UFUNCTION()
	int32 Compute(int32 X) const { return bReloaded ? (X * 3 + VersionTag) : AddedField; }
}
/** @end */
/**
 * @begin v2-alt-branch
 * @parent v1-initial
 * @summary Alternate rollback recovery branch for Rollback_FixAfterFailedReload.
 * @topic HotReload
 */
// Intentional rollback branch for Rollback_FixAfterFailedReload
class AHR_83_Rollback_FixAfte : AActor
{
	UPROPERTY()
	int32 VersionTag = 83;
	UFUNCTION()
	int32 Compute(int32 X) const { return X + VersionTag + 1; }
}
/** @end */
