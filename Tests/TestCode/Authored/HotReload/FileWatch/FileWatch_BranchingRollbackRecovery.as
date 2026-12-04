/**
 * @version v1
 * @summary HotReload evolution tree for FileWatch_BranchingRollbackRecovery.
 * @topic HotReload
 * @topic FileWatch
 */
/**
 * @begin v1-initial
 * @summary Initial baseline version for FileWatch_BranchingRollbackRecovery.
 * @topic HotReload
 */
class AHR_94_FileWatch_Branch : AActor
{
	UPROPERTY()
	int32 VersionTag = 94;
	UFUNCTION()
	int32 Compute(int32 X) const { return X + VersionTag; }
}
/** @end */
/**
 * @begin v2-evolved
 * @parent v1-initial
 * @summary First reload evolution for FileWatch_BranchingRollbackRecovery.
 * @topic HotReload
 */
class AHR_94_FileWatch_Branch : AActor
{
	UPROPERTY()
	int32 VersionTag = 194;
	UPROPERTY()
	int32 AddedField = 294;
	UFUNCTION()
	int32 Compute(int32 X) const { return X * 2 + VersionTag + AddedField; }
}
/** @end */
/**
 * @begin v3-final
 * @parent v2-evolved
 * @summary Second reload evolution for FileWatch_BranchingRollbackRecovery.
 * @topic HotReload
 */
class AHR_94_FileWatch_Branch : AActor
{
	UPROPERTY()
	int32 VersionTag = 394;
	UPROPERTY()
	int32 AddedField = 494;
	UPROPERTY()
	bool bReloaded = true;
	UFUNCTION()
	int32 Compute(int32 X) const { return bReloaded ? (X * 3 + VersionTag) : AddedField; }
}
/** @end */
/**
 * @begin v2-alt-branch
 * @parent v1-initial
 * @summary Alternate rollback recovery branch for FileWatch_BranchingRollbackRecovery.
 * @topic HotReload
 */
// Intentional rollback branch for FileWatch_BranchingRollbackRecovery
class AHR_94_FileWatch_Branch : AActor
{
	UPROPERTY()
	int32 VersionTag = 94;
	UFUNCTION()
	int32 Compute(int32 X) const { return X + VersionTag + 1; }
}
/** @end */
