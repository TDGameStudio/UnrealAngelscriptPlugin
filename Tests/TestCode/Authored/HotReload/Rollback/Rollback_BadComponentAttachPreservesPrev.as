/**
 * @version v1
 * @summary HotReload evolution tree for Rollback_BadComponentAttachPreservesPrev.
 * @topic HotReload
 * @topic Rollback
 */
/**
 * @begin v1-initial
 * @summary Initial baseline version for Rollback_BadComponentAttachPreservesPrev.
 * @topic HotReload
 */
class AHR_81_Rollback_BadComp : AActor
{
	UPROPERTY()
	int32 VersionTag = 81;
	UFUNCTION()
	int32 Compute(int32 X) const { return X + VersionTag; }
}
/** @end */
/**
 * @begin v2-evolved
 * @parent v1-initial
 * @summary First reload evolution for Rollback_BadComponentAttachPreservesPrev.
 * @topic HotReload
 */
class AHR_81_Rollback_BadComp : AActor
{
	UPROPERTY()
	int32 VersionTag = 181;
	UPROPERTY()
	int32 AddedField = 281;
	UFUNCTION()
	int32 Compute(int32 X) const { return X * 2 + VersionTag + AddedField; }
}
/** @end */
/**
 * @begin v3-final
 * @parent v2-evolved
 * @summary Second reload evolution for Rollback_BadComponentAttachPreservesPrev.
 * @topic HotReload
 */
class AHR_81_Rollback_BadComp : AActor
{
	UPROPERTY()
	int32 VersionTag = 381;
	UPROPERTY()
	int32 AddedField = 481;
	UPROPERTY()
	bool bReloaded = true;
	UFUNCTION()
	int32 Compute(int32 X) const { return bReloaded ? (X * 3 + VersionTag) : AddedField; }
}
/** @end */
/**
 * @begin v2-alt-branch
 * @parent v1-initial
 * @summary Alternate rollback recovery branch for Rollback_BadComponentAttachPreservesPrev.
 * @topic HotReload
 */
// Intentional rollback branch for Rollback_BadComponentAttachPreservesPrev
class AHR_81_Rollback_BadComp : AActor
{
	UPROPERTY()
	int32 VersionTag = 81;
	UFUNCTION()
	int32 Compute(int32 X) const { return X + VersionTag + 1; }
}
/** @end */
