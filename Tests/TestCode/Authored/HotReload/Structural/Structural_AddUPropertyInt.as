/**
 * @version v1
 * @summary HotReload evolution tree for Structural_AddUPropertyInt.
 * @topic HotReload
 * @topic Structural
 */
/**
 * @begin v1-initial
 * @summary Initial baseline version for Structural_AddUPropertyInt.
 * @topic HotReload
 */
class AHR_21_Structural_AddUP : AActor
{
	UPROPERTY()
	int32 VersionTag = 21;
	UFUNCTION()
	int32 Compute(int32 X) const { return X + VersionTag; }
}
/** @end */
/**
 * @begin v2-evolved
 * @parent v1-initial
 * @summary First reload evolution for Structural_AddUPropertyInt.
 * @topic HotReload
 */
class AHR_21_Structural_AddUP : AActor
{
	UPROPERTY()
	int32 VersionTag = 121;
	UPROPERTY()
	int32 AddedField = 221;
	UFUNCTION()
	int32 Compute(int32 X) const { return X * 2 + VersionTag + AddedField; }
}
/** @end */
/**
 * @begin v3-final
 * @parent v2-evolved
 * @summary Second reload evolution for Structural_AddUPropertyInt.
 * @topic HotReload
 */
class AHR_21_Structural_AddUP : AActor
{
	UPROPERTY()
	int32 VersionTag = 321;
	UPROPERTY()
	int32 AddedField = 421;
	UPROPERTY()
	bool bReloaded = true;
	UFUNCTION()
	int32 Compute(int32 X) const { return bReloaded ? (X * 3 + VersionTag) : AddedField; }
}
/** @end */
/**
 * @begin v2-alt-branch
 * @parent v1-initial
 * @summary Alternate rollback recovery branch for Structural_AddUPropertyInt.
 * @topic HotReload
 */
// Intentional rollback branch for Structural_AddUPropertyInt
class AHR_21_Structural_AddUP : AActor
{
	UPROPERTY()
	int32 VersionTag = 21;
	UFUNCTION()
	int32 Compute(int32 X) const { return X + VersionTag + 1; }
}
/** @end */
