/**
 * @version v1
 * @summary HotReload evolution tree for Structural_ChangeUFunctionReturn.
 * @topic HotReload
 * @topic Structural
 */
/**
 * @begin v1-initial
 * @summary Initial baseline version for Structural_ChangeUFunctionReturn.
 * @topic HotReload
 */
class AHR_30_Structural_Chang : AActor
{
	UPROPERTY()
	int32 VersionTag = 30;
	UFUNCTION()
	int32 Compute(int32 X) const { return X + VersionTag; }
}
/** @end */
/**
 * @begin v2-evolved
 * @parent v1-initial
 * @summary First reload evolution for Structural_ChangeUFunctionReturn.
 * @topic HotReload
 */
class AHR_30_Structural_Chang : AActor
{
	UPROPERTY()
	int32 VersionTag = 130;
	UPROPERTY()
	int32 AddedField = 230;
	UFUNCTION()
	int32 Compute(int32 X) const { return X * 2 + VersionTag + AddedField; }
}
/** @end */
/**
 * @begin v3-final
 * @parent v2-evolved
 * @summary Second reload evolution for Structural_ChangeUFunctionReturn.
 * @topic HotReload
 */
class AHR_30_Structural_Chang : AActor
{
	UPROPERTY()
	int32 VersionTag = 330;
	UPROPERTY()
	int32 AddedField = 430;
	UPROPERTY()
	bool bReloaded = true;
	UFUNCTION()
	int32 Compute(int32 X) const { return bReloaded ? (X * 3 + VersionTag) : AddedField; }
}
/** @end */
/**
 * @begin v2-alt-branch
 * @parent v1-initial
 * @summary Alternate rollback recovery branch for Structural_ChangeUFunctionReturn.
 * @topic HotReload
 */
// Intentional rollback branch for Structural_ChangeUFunctionReturn
class AHR_30_Structural_Chang : AActor
{
	UPROPERTY()
	int32 VersionTag = 30;
	UFUNCTION()
	int32 Compute(int32 X) const { return X + VersionTag + 1; }
}
/** @end */
