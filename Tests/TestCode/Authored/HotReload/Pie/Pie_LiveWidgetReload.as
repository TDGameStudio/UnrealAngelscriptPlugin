/**
 * @version v1
 * @summary HotReload evolution tree for Pie_LiveWidgetReload.
 * @topic HotReload
 * @topic Pie
 */
/**
 * @begin v1-initial
 * @summary Initial baseline version for Pie_LiveWidgetReload.
 * @topic HotReload
 */
class AHR_71_Pie_LiveWidgetRe : AActor
{
	UPROPERTY()
	int32 VersionTag = 71;
	UFUNCTION()
	int32 Compute(int32 X) const { return X + VersionTag; }
}
/** @end */
/**
 * @begin v2-evolved
 * @parent v1-initial
 * @summary First reload evolution for Pie_LiveWidgetReload.
 * @topic HotReload
 */
class AHR_71_Pie_LiveWidgetRe : AActor
{
	UPROPERTY()
	int32 VersionTag = 171;
	UPROPERTY()
	int32 AddedField = 271;
	UFUNCTION()
	int32 Compute(int32 X) const { return X * 2 + VersionTag + AddedField; }
}
/** @end */
/**
 * @begin v3-final
 * @parent v2-evolved
 * @summary Second reload evolution for Pie_LiveWidgetReload.
 * @topic HotReload
 */
class AHR_71_Pie_LiveWidgetRe : AActor
{
	UPROPERTY()
	int32 VersionTag = 371;
	UPROPERTY()
	int32 AddedField = 471;
	UPROPERTY()
	bool bReloaded = true;
	UFUNCTION()
	int32 Compute(int32 X) const { return bReloaded ? (X * 3 + VersionTag) : AddedField; }
}
/** @end */
/**
 * @begin v2-alt-branch
 * @parent v1-initial
 * @summary Alternate rollback recovery branch for Pie_LiveWidgetReload.
 * @topic HotReload
 */
// Intentional rollback branch for Pie_LiveWidgetReload
class AHR_71_Pie_LiveWidgetRe : AActor
{
	UPROPERTY()
	int32 VersionTag = 71;
	UFUNCTION()
	int32 Compute(int32 X) const { return X + VersionTag + 1; }
}
/** @end */
