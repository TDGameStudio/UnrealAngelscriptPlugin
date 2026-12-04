/**
 * @version v1
 * @summary HotReload evolution tree for Soft_StaticMethodBodyUpdate.
 * @topic HotReload
 * @topic Soft
 */
/**
 * @begin v1-initial
 * @summary Initial baseline version for Soft_StaticMethodBodyUpdate.
 * @topic HotReload
 */
class AHR_10_Soft_StaticMetho : AActor
{
	UPROPERTY()
	int32 VersionTag = 10;
	UFUNCTION()
	int32 Compute(int32 X) const { return X + VersionTag; }
}
/** @end */
/**
 * @begin v2-evolved
 * @parent v1-initial
 * @summary First reload evolution for Soft_StaticMethodBodyUpdate.
 * @topic HotReload
 */
class AHR_10_Soft_StaticMetho : AActor
{
	UPROPERTY()
	int32 VersionTag = 110;
	UPROPERTY()
	int32 AddedField = 210;
	UFUNCTION()
	int32 Compute(int32 X) const { return X * 2 + VersionTag + AddedField; }
}
/** @end */
/**
 * @begin v3-final
 * @parent v2-evolved
 * @summary Second reload evolution for Soft_StaticMethodBodyUpdate.
 * @topic HotReload
 */
class AHR_10_Soft_StaticMetho : AActor
{
	UPROPERTY()
	int32 VersionTag = 310;
	UPROPERTY()
	int32 AddedField = 410;
	UPROPERTY()
	bool bReloaded = true;
	UFUNCTION()
	int32 Compute(int32 X) const { return bReloaded ? (X * 3 + VersionTag) : AddedField; }
}
/** @end */
/**
 * @begin v2-alt-branch
 * @parent v1-initial
 * @summary Alternate rollback recovery branch for Soft_StaticMethodBodyUpdate.
 * @topic HotReload
 */
// Intentional rollback branch for Soft_StaticMethodBodyUpdate
class AHR_10_Soft_StaticMetho : AActor
{
	UPROPERTY()
	int32 VersionTag = 10;
	UFUNCTION()
	int32 Compute(int32 X) const { return X + VersionTag + 1; }
}
/** @end */
