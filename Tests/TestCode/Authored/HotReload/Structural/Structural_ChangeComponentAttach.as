/**
 * @version v1
 * @summary HotReload evolution tree for Structural_ChangeComponentAttach.
 * @topic HotReload
 * @topic Structural
 */
/**
 * @begin v1-initial
 * @summary Initial baseline version for Structural_ChangeComponentAttach.
 * @topic HotReload
 */
class AHR_35_Structural_Chang : AActor
{
	UPROPERTY()
	int32 VersionTag = 35;
	UFUNCTION()
	int32 Compute(int32 X) const { return X + VersionTag; }
}
/** @end */
/**
 * @begin v2-evolved
 * @parent v1-initial
 * @summary First reload evolution for Structural_ChangeComponentAttach.
 * @topic HotReload
 */
class AHR_35_Structural_Chang : AActor
{
	UPROPERTY()
	int32 VersionTag = 135;
	UPROPERTY()
	int32 AddedField = 235;
	UFUNCTION()
	int32 Compute(int32 X) const { return X * 2 + VersionTag + AddedField; }
}
/** @end */
/**
 * @begin v3-final
 * @parent v2-evolved
 * @summary Second reload evolution for Structural_ChangeComponentAttach.
 * @topic HotReload
 */
class AHR_35_Structural_Chang : AActor
{
	UPROPERTY()
	int32 VersionTag = 335;
	UPROPERTY()
	int32 AddedField = 435;
	UPROPERTY()
	bool bReloaded = true;
	UFUNCTION()
	int32 Compute(int32 X) const { return bReloaded ? (X * 3 + VersionTag) : AddedField; }
}
/** @end */
/**
 * @begin v2-alt-branch
 * @parent v1-initial
 * @summary Alternate rollback recovery branch for Structural_ChangeComponentAttach.
 * @topic HotReload
 */
// Intentional rollback branch for Structural_ChangeComponentAttach
class AHR_35_Structural_Chang : AActor
{
	UPROPERTY()
	int32 VersionTag = 35;
	UFUNCTION()
	int32 Compute(int32 X) const { return X + VersionTag + 1; }
}
/** @end */
