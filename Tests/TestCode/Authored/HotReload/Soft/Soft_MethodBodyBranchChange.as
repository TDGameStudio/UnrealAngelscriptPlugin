/**
 * @version v1
 * @summary HotReload evolution tree for Soft_MethodBodyBranchChange.
 * @topic HotReload
 * @topic Soft
 */
/**
 * @begin v1-initial
 * @summary Initial baseline version for Soft_MethodBodyBranchChange.
 * @topic HotReload
 */
class AHR_2_Soft_MethodBodyB : AActor
{
	UPROPERTY()
	int32 VersionTag = 2;
	UFUNCTION()
	int32 Compute(int32 X) const { return X + VersionTag; }
}
/** @end */
/**
 * @begin v2-evolved
 * @parent v1-initial
 * @summary First reload evolution for Soft_MethodBodyBranchChange.
 * @topic HotReload
 */
class AHR_2_Soft_MethodBodyB : AActor
{
	UPROPERTY()
	int32 VersionTag = 102;
	UPROPERTY()
	int32 AddedField = 202;
	UFUNCTION()
	int32 Compute(int32 X) const { return X * 2 + VersionTag + AddedField; }
}
/** @end */
/**
 * @begin v3-final
 * @parent v2-evolved
 * @summary Second reload evolution for Soft_MethodBodyBranchChange.
 * @topic HotReload
 */
class AHR_2_Soft_MethodBodyB : AActor
{
	UPROPERTY()
	int32 VersionTag = 302;
	UPROPERTY()
	int32 AddedField = 402;
	UPROPERTY()
	bool bReloaded = true;
	UFUNCTION()
	int32 Compute(int32 X) const { return bReloaded ? (X * 3 + VersionTag) : AddedField; }
}
/** @end */
/**
 * @begin v2-alt-branch
 * @parent v1-initial
 * @summary Alternate rollback recovery branch for Soft_MethodBodyBranchChange.
 * @topic HotReload
 */
// Intentional rollback branch for Soft_MethodBodyBranchChange
class AHR_2_Soft_MethodBodyB : AActor
{
	UPROPERTY()
	int32 VersionTag = 2;
	UFUNCTION()
	int32 Compute(int32 X) const { return X + VersionTag + 1; }
}
/** @end */
