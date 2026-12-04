/**
 * @version v1
 * @summary HotReload evolution tree for Pie_LiveTimerCallbackReload.
 * @topic HotReload
 * @topic Pie
 */
/**
 * @begin v1-initial
 * @summary Initial baseline version for Pie_LiveTimerCallbackReload.
 * @topic HotReload
 */
class AHR_72_Pie_LiveTimerCal : AActor
{
	UPROPERTY()
	int32 VersionTag = 72;
	UFUNCTION()
	int32 Compute(int32 X) const { return X + VersionTag; }
}
/** @end */
/**
 * @begin v2-evolved
 * @parent v1-initial
 * @summary First reload evolution for Pie_LiveTimerCallbackReload.
 * @topic HotReload
 */
class AHR_72_Pie_LiveTimerCal : AActor
{
	UPROPERTY()
	int32 VersionTag = 172;
	UPROPERTY()
	int32 AddedField = 272;
	UFUNCTION()
	int32 Compute(int32 X) const { return X * 2 + VersionTag + AddedField; }
}
/** @end */
/**
 * @begin v3-final
 * @parent v2-evolved
 * @summary Second reload evolution for Pie_LiveTimerCallbackReload.
 * @topic HotReload
 */
class AHR_72_Pie_LiveTimerCal : AActor
{
	UPROPERTY()
	int32 VersionTag = 372;
	UPROPERTY()
	int32 AddedField = 472;
	UPROPERTY()
	bool bReloaded = true;
	UFUNCTION()
	int32 Compute(int32 X) const { return bReloaded ? (X * 3 + VersionTag) : AddedField; }
}
/** @end */
/**
 * @begin v2-alt-branch
 * @parent v1-initial
 * @summary Alternate rollback recovery branch for Pie_LiveTimerCallbackReload.
 * @topic HotReload
 */
// Intentional rollback branch for Pie_LiveTimerCallbackReload
class AHR_72_Pie_LiveTimerCal : AActor
{
	UPROPERTY()
	int32 VersionTag = 72;
	UFUNCTION()
	int32 Compute(int32 X) const { return X + VersionTag + 1; }
}
/** @end */
