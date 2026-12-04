/**
 * @version v1
 * @summary HotReload evolution tree for Structural_DataTableRowStructChange.
 * @topic HotReload
 * @topic Structural
 */
/**
 * @begin v1-initial
 * @summary Initial baseline version for Structural_DataTableRowStructChange.
 * @topic HotReload
 */
class AHR_53_Structural_DataT : AActor
{
	UPROPERTY()
	int32 VersionTag = 53;
	UFUNCTION()
	int32 Compute(int32 X) const { return X + VersionTag; }
}
/** @end */
/**
 * @begin v2-evolved
 * @parent v1-initial
 * @summary First reload evolution for Structural_DataTableRowStructChange.
 * @topic HotReload
 */
class AHR_53_Structural_DataT : AActor
{
	UPROPERTY()
	int32 VersionTag = 153;
	UPROPERTY()
	int32 AddedField = 253;
	UFUNCTION()
	int32 Compute(int32 X) const { return X * 2 + VersionTag + AddedField; }
}
/** @end */
/**
 * @begin v3-final
 * @parent v2-evolved
 * @summary Second reload evolution for Structural_DataTableRowStructChange.
 * @topic HotReload
 */
class AHR_53_Structural_DataT : AActor
{
	UPROPERTY()
	int32 VersionTag = 353;
	UPROPERTY()
	int32 AddedField = 453;
	UPROPERTY()
	bool bReloaded = true;
	UFUNCTION()
	int32 Compute(int32 X) const { return bReloaded ? (X * 3 + VersionTag) : AddedField; }
}
/** @end */
/**
 * @begin v2-alt-branch
 * @parent v1-initial
 * @summary Alternate rollback recovery branch for Structural_DataTableRowStructChange.
 * @topic HotReload
 */
// Intentional rollback branch for Structural_DataTableRowStructChange
class AHR_53_Structural_DataT : AActor
{
	UPROPERTY()
	int32 VersionTag = 53;
	UFUNCTION()
	int32 Compute(int32 X) const { return X + VersionTag + 1; }
}
/** @end */
