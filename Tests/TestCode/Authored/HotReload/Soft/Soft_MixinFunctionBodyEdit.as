/**
 * @version v1
 * @summary HotReload evolution tree for Soft_MixinFunctionBodyEdit.
 * @topic HotReload
 * @topic Soft
 */
/**
 * @begin v1-initial
 * @summary Initial baseline version for Soft_MixinFunctionBodyEdit.
 * @topic HotReload
 */
class AHR_18_Soft_MixinFuncti : AActor
{
	UPROPERTY()
	int32 VersionTag = 18;
	UFUNCTION()
	int32 Compute(int32 X) const { return X + VersionTag; }
}
/** @end */
/**
 * @begin v2-evolved
 * @parent v1-initial
 * @summary First reload evolution for Soft_MixinFunctionBodyEdit.
 * @topic HotReload
 */
class AHR_18_Soft_MixinFuncti : AActor
{
	UPROPERTY()
	int32 VersionTag = 118;
	UPROPERTY()
	int32 AddedField = 218;
	UFUNCTION()
	int32 Compute(int32 X) const { return X * 2 + VersionTag + AddedField; }
}
/** @end */
/**
 * @begin v3-final
 * @parent v2-evolved
 * @summary Second reload evolution for Soft_MixinFunctionBodyEdit.
 * @topic HotReload
 */
class AHR_18_Soft_MixinFuncti : AActor
{
	UPROPERTY()
	int32 VersionTag = 318;
	UPROPERTY()
	int32 AddedField = 418;
	UPROPERTY()
	bool bReloaded = true;
	UFUNCTION()
	int32 Compute(int32 X) const { return bReloaded ? (X * 3 + VersionTag) : AddedField; }
}
/** @end */
/**
 * @begin v2-alt-branch
 * @parent v1-initial
 * @summary Alternate rollback recovery branch for Soft_MixinFunctionBodyEdit.
 * @topic HotReload
 */
// Intentional rollback branch for Soft_MixinFunctionBodyEdit
class AHR_18_Soft_MixinFuncti : AActor
{
	UPROPERTY()
	int32 VersionTag = 18;
	UFUNCTION()
	int32 Compute(int32 X) const { return X + VersionTag + 1; }
}
/** @end */
