/**
 * @version v1
 * @summary HotReload evolution tree for Soft_DelegateCallbackBodyEdit.
 * @topic HotReload
 * @topic Soft
 */
/**
 * @begin v1-initial
 * @summary Initial baseline version for Soft_DelegateCallbackBodyEdit.
 * @topic HotReload
 */
class AHR_13_Soft_DelegateCal : AActor
{
	UPROPERTY()
	int32 VersionTag = 13;
	UFUNCTION()
	int32 Compute(int32 X) const { return X + VersionTag; }
}
/** @end */
/**
 * @begin v2-evolved
 * @parent v1-initial
 * @summary First reload evolution for Soft_DelegateCallbackBodyEdit.
 * @topic HotReload
 */
class AHR_13_Soft_DelegateCal : AActor
{
	UPROPERTY()
	int32 VersionTag = 113;
	UPROPERTY()
	int32 AddedField = 213;
	UFUNCTION()
	int32 Compute(int32 X) const { return X * 2 + VersionTag + AddedField; }
}
/** @end */
/**
 * @begin v3-final
 * @parent v2-evolved
 * @summary Second reload evolution for Soft_DelegateCallbackBodyEdit.
 * @topic HotReload
 */
class AHR_13_Soft_DelegateCal : AActor
{
	UPROPERTY()
	int32 VersionTag = 313;
	UPROPERTY()
	int32 AddedField = 413;
	UPROPERTY()
	bool bReloaded = true;
	UFUNCTION()
	int32 Compute(int32 X) const { return bReloaded ? (X * 3 + VersionTag) : AddedField; }
}
/** @end */
/**
 * @begin v2-alt-branch
 * @parent v1-initial
 * @summary Alternate rollback recovery branch for Soft_DelegateCallbackBodyEdit.
 * @topic HotReload
 */
// Intentional rollback branch for Soft_DelegateCallbackBodyEdit
class AHR_13_Soft_DelegateCal : AActor
{
	UPROPERTY()
	int32 VersionTag = 13;
	UFUNCTION()
	int32 Compute(int32 X) const { return X + VersionTag + 1; }
}
/** @end */
