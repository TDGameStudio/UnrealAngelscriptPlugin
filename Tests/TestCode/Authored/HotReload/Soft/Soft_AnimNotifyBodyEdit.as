/**
 * @version v1
 * @summary HotReload evolution tree for Soft_AnimNotifyBodyEdit.
 * @topic HotReload
 * @topic Soft
 */
/**
 * @begin v1-initial
 * @summary Initial baseline version for Soft_AnimNotifyBodyEdit.
 * @topic HotReload
 */
class AHR_14_Soft_AnimNotifyB : AActor
{
	UPROPERTY()
	int32 VersionTag = 14;
	UFUNCTION()
	int32 Compute(int32 X) const { return X + VersionTag; }
}
/** @end */
/**
 * @begin v2-evolved
 * @parent v1-initial
 * @summary First reload evolution for Soft_AnimNotifyBodyEdit.
 * @topic HotReload
 */
class AHR_14_Soft_AnimNotifyB : AActor
{
	UPROPERTY()
	int32 VersionTag = 114;
	UPROPERTY()
	int32 AddedField = 214;
	UFUNCTION()
	int32 Compute(int32 X) const { return X * 2 + VersionTag + AddedField; }
}
/** @end */
/**
 * @begin v3-final
 * @parent v2-evolved
 * @summary Second reload evolution for Soft_AnimNotifyBodyEdit.
 * @topic HotReload
 */
class AHR_14_Soft_AnimNotifyB : AActor
{
	UPROPERTY()
	int32 VersionTag = 314;
	UPROPERTY()
	int32 AddedField = 414;
	UPROPERTY()
	bool bReloaded = true;
	UFUNCTION()
	int32 Compute(int32 X) const { return bReloaded ? (X * 3 + VersionTag) : AddedField; }
}
/** @end */
/**
 * @begin v2-alt-branch
 * @parent v1-initial
 * @summary Alternate rollback recovery branch for Soft_AnimNotifyBodyEdit.
 * @topic HotReload
 */
// Intentional rollback branch for Soft_AnimNotifyBodyEdit
class AHR_14_Soft_AnimNotifyB : AActor
{
	UPROPERTY()
	int32 VersionTag = 14;
	UFUNCTION()
	int32 Compute(int32 X) const { return X + VersionTag + 1; }
}
/** @end */
