/**
 * @version v1
 * @summary HotReload evolution tree for Soft_LogMessageChanged.
 * @topic HotReload
 * @topic Soft
 */
/**
 * @begin v1-initial
 * @summary Initial baseline version for Soft_LogMessageChanged.
 * @topic HotReload
 */
class AHR_7_Soft_LogMessageC : AActor
{
	UPROPERTY()
	int32 VersionTag = 7;
	UFUNCTION()
	int32 Compute(int32 X) const { return X + VersionTag; }
}
/** @end */
/**
 * @begin v2-evolved
 * @parent v1-initial
 * @summary First reload evolution for Soft_LogMessageChanged.
 * @topic HotReload
 */
class AHR_7_Soft_LogMessageC : AActor
{
	UPROPERTY()
	int32 VersionTag = 107;
	UPROPERTY()
	int32 AddedField = 207;
	UFUNCTION()
	int32 Compute(int32 X) const { return X * 2 + VersionTag + AddedField; }
}
/** @end */
/**
 * @begin v3-final
 * @parent v2-evolved
 * @summary Second reload evolution for Soft_LogMessageChanged.
 * @topic HotReload
 */
class AHR_7_Soft_LogMessageC : AActor
{
	UPROPERTY()
	int32 VersionTag = 307;
	UPROPERTY()
	int32 AddedField = 407;
	UPROPERTY()
	bool bReloaded = true;
	UFUNCTION()
	int32 Compute(int32 X) const { return bReloaded ? (X * 3 + VersionTag) : AddedField; }
}
/** @end */
/**
 * @begin v2-alt-branch
 * @parent v1-initial
 * @summary Alternate rollback recovery branch for Soft_LogMessageChanged.
 * @topic HotReload
 */
// Intentional rollback branch for Soft_LogMessageChanged
class AHR_7_Soft_LogMessageC : AActor
{
	UPROPERTY()
	int32 VersionTag = 7;
	UFUNCTION()
	int32 Compute(int32 X) const { return X + VersionTag + 1; }
}
/** @end */
