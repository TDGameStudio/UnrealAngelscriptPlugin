/**
 * @version v1
 * @summary HotReload evolution tree for Structural_DataAssetSchemaUpdate.
 * @topic HotReload
 * @topic Structural
 */
/**
 * @begin v1-initial
 * @summary Initial baseline version for Structural_DataAssetSchemaUpdate.
 * @topic HotReload
 */
class AHR_60_Structural_DataA : AActor
{
	UPROPERTY()
	int32 VersionTag = 60;
	UFUNCTION()
	int32 Compute(int32 X) const { return X + VersionTag; }
}
/** @end */
/**
 * @begin v2-evolved
 * @parent v1-initial
 * @summary First reload evolution for Structural_DataAssetSchemaUpdate.
 * @topic HotReload
 */
class AHR_60_Structural_DataA : AActor
{
	UPROPERTY()
	int32 VersionTag = 160;
	UPROPERTY()
	int32 AddedField = 260;
	UFUNCTION()
	int32 Compute(int32 X) const { return X * 2 + VersionTag + AddedField; }
}
/** @end */
/**
 * @begin v3-final
 * @parent v2-evolved
 * @summary Second reload evolution for Structural_DataAssetSchemaUpdate.
 * @topic HotReload
 */
class AHR_60_Structural_DataA : AActor
{
	UPROPERTY()
	int32 VersionTag = 360;
	UPROPERTY()
	int32 AddedField = 460;
	UPROPERTY()
	bool bReloaded = true;
	UFUNCTION()
	int32 Compute(int32 X) const { return bReloaded ? (X * 3 + VersionTag) : AddedField; }
}
/** @end */
/**
 * @begin v2-alt-branch
 * @parent v1-initial
 * @summary Alternate rollback recovery branch for Structural_DataAssetSchemaUpdate.
 * @topic HotReload
 */
// Intentional rollback branch for Structural_DataAssetSchemaUpdate
class AHR_60_Structural_DataA : AActor
{
	UPROPERTY()
	int32 VersionTag = 60;
	UFUNCTION()
	int32 Compute(int32 X) const { return X + VersionTag + 1; }
}
/** @end */
