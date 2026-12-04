/**
 * @version v1
 * @summary HotReload evolution tree for Rollback_CyclicInheritPreservesPrev.
 * @topic HotReload
 * @topic Rollback
 */
/**
 * @begin v1-initial
 * @summary Initial baseline version for Rollback_CyclicInheritPreservesPrev.
 * @topic HotReload
 */
class AHR_82_Rollback_CyclicI : AActor
{
	UPROPERTY()
	int32 VersionTag = 82;
	UFUNCTION()
	int32 Compute(int32 X) const { return X + VersionTag; }
}
/** @end */
/**
 * @begin v2-evolved
 * @parent v1-initial
 * @summary First reload evolution for Rollback_CyclicInheritPreservesPrev.
 * @topic HotReload
 */
class AHR_82_Rollback_CyclicI : AActor
{
	UPROPERTY()
	int32 VersionTag = 182;
	UPROPERTY()
	int32 AddedField = 282;
	UFUNCTION()
	int32 Compute(int32 X) const { return X * 2 + VersionTag + AddedField; }
}
/** @end */
/**
 * @begin v3-final
 * @parent v2-evolved
 * @summary Second reload evolution for Rollback_CyclicInheritPreservesPrev.
 * @topic HotReload
 */
class AHR_82_Rollback_CyclicI : AActor
{
	UPROPERTY()
	int32 VersionTag = 382;
	UPROPERTY()
	int32 AddedField = 482;
	UPROPERTY()
	bool bReloaded = true;
	UFUNCTION()
	int32 Compute(int32 X) const { return bReloaded ? (X * 3 + VersionTag) : AddedField; }
}
/** @end */
/**
 * @begin v2-alt-branch
 * @parent v1-initial
 * @summary Alternate rollback recovery branch for Rollback_CyclicInheritPreservesPrev.
 * @topic HotReload
 */
// Intentional rollback branch for Rollback_CyclicInheritPreservesPrev
class AHR_82_Rollback_CyclicI : AActor
{
	UPROPERTY()
	int32 VersionTag = 82;
	UFUNCTION()
	int32 Compute(int32 X) const { return X + VersionTag + 1; }
}
/** @end */
