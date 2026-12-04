/**
 * @version v1
 * @summary HotReload evolution tree for FileWatch_DependencyCascadeReload.
 * @topic HotReload
 * @topic FileWatch
 */
/**
 * @begin v1-initial
 * @summary Initial baseline version for FileWatch_DependencyCascadeReload.
 * @topic HotReload
 */
class AHR_95_FileWatch_Depend : AActor
{
	UPROPERTY()
	int32 VersionTag = 95;
	UFUNCTION()
	int32 Compute(int32 X) const { return X + VersionTag; }
}
/** @end */
/**
 * @begin v2-evolved
 * @parent v1-initial
 * @summary First reload evolution for FileWatch_DependencyCascadeReload.
 * @topic HotReload
 */
class AHR_95_FileWatch_Depend : AActor
{
	UPROPERTY()
	int32 VersionTag = 195;
	UPROPERTY()
	int32 AddedField = 295;
	UFUNCTION()
	int32 Compute(int32 X) const { return X * 2 + VersionTag + AddedField; }
}
/** @end */
/**
 * @begin v3-final
 * @parent v2-evolved
 * @summary Second reload evolution for FileWatch_DependencyCascadeReload.
 * @topic HotReload
 */
class AHR_95_FileWatch_Depend : AActor
{
	UPROPERTY()
	int32 VersionTag = 395;
	UPROPERTY()
	int32 AddedField = 495;
	UPROPERTY()
	bool bReloaded = true;
	UFUNCTION()
	int32 Compute(int32 X) const { return bReloaded ? (X * 3 + VersionTag) : AddedField; }
}
/** @end */
/**
 * @begin v2-alt-branch
 * @parent v1-initial
 * @summary Alternate rollback recovery branch for FileWatch_DependencyCascadeReload.
 * @topic HotReload
 */
// Intentional rollback branch for FileWatch_DependencyCascadeReload
class AHR_95_FileWatch_Depend : AActor
{
	UPROPERTY()
	int32 VersionTag = 95;
	UFUNCTION()
	int32 Compute(int32 X) const { return X + VersionTag + 1; }
}
/** @end */
