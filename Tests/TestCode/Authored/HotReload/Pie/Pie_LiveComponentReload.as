/**
 * @version v1
 * @summary HotReload evolution tree for Pie_LiveComponentReload.
 * @topic HotReload
 * @topic Pie
 */
/**
 * @begin v1-initial
 * @summary Initial baseline version for Pie_LiveComponentReload.
 * @topic HotReload
 */
class AHR_68_Pie_LiveComponen : AActor
{
	UPROPERTY()
	int32 VersionTag = 68;
	UFUNCTION()
	int32 Compute(int32 X) const { return X + VersionTag; }
}
/** @end */
/**
 * @begin v2-evolved
 * @parent v1-initial
 * @summary First reload evolution for Pie_LiveComponentReload.
 * @topic HotReload
 */
class AHR_68_Pie_LiveComponen : AActor
{
	UPROPERTY()
	int32 VersionTag = 168;
	UPROPERTY()
	int32 AddedField = 268;
	UFUNCTION()
	int32 Compute(int32 X) const { return X * 2 + VersionTag + AddedField; }
}
/** @end */
/**
 * @begin v3-final
 * @parent v2-evolved
 * @summary Second reload evolution for Pie_LiveComponentReload.
 * @topic HotReload
 */
class AHR_68_Pie_LiveComponen : AActor
{
	UPROPERTY()
	int32 VersionTag = 368;
	UPROPERTY()
	int32 AddedField = 468;
	UPROPERTY()
	bool bReloaded = true;
	UFUNCTION()
	int32 Compute(int32 X) const { return bReloaded ? (X * 3 + VersionTag) : AddedField; }
}
/** @end */
/**
 * @begin v2-alt-branch
 * @parent v1-initial
 * @summary Alternate rollback recovery branch for Pie_LiveComponentReload.
 * @topic HotReload
 */
// Intentional rollback branch for Pie_LiveComponentReload
class AHR_68_Pie_LiveComponen : AActor
{
	UPROPERTY()
	int32 VersionTag = 68;
	UFUNCTION()
	int32 Compute(int32 X) const { return X + VersionTag + 1; }
}
/** @end */
