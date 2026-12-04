/**
 * @version v1
 * @summary HotReload evolution tree for Pie_LiveActorPropertyPreserve.
 * @topic HotReload
 * @topic Pie
 */
/**
 * @begin v1-initial
 * @summary Initial baseline version for Pie_LiveActorPropertyPreserve.
 * @topic HotReload
 */
class AHR_67_Pie_LiveActorPro : AActor
{
	UPROPERTY()
	int32 VersionTag = 67;
	UFUNCTION()
	int32 Compute(int32 X) const { return X + VersionTag; }
}
/** @end */
/**
 * @begin v2-evolved
 * @parent v1-initial
 * @summary First reload evolution for Pie_LiveActorPropertyPreserve.
 * @topic HotReload
 */
class AHR_67_Pie_LiveActorPro : AActor
{
	UPROPERTY()
	int32 VersionTag = 167;
	UPROPERTY()
	int32 AddedField = 267;
	UFUNCTION()
	int32 Compute(int32 X) const { return X * 2 + VersionTag + AddedField; }
}
/** @end */
/**
 * @begin v3-final
 * @parent v2-evolved
 * @summary Second reload evolution for Pie_LiveActorPropertyPreserve.
 * @topic HotReload
 */
class AHR_67_Pie_LiveActorPro : AActor
{
	UPROPERTY()
	int32 VersionTag = 367;
	UPROPERTY()
	int32 AddedField = 467;
	UPROPERTY()
	bool bReloaded = true;
	UFUNCTION()
	int32 Compute(int32 X) const { return bReloaded ? (X * 3 + VersionTag) : AddedField; }
}
/** @end */
/**
 * @begin v2-alt-branch
 * @parent v1-initial
 * @summary Alternate rollback recovery branch for Pie_LiveActorPropertyPreserve.
 * @topic HotReload
 */
// Intentional rollback branch for Pie_LiveActorPropertyPreserve
class AHR_67_Pie_LiveActorPro : AActor
{
	UPROPERTY()
	int32 VersionTag = 67;
	UFUNCTION()
	int32 Compute(int32 X) const { return X + VersionTag + 1; }
}
/** @end */
