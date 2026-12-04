/**
 * @version v1
 * @summary HotReload evolution tree for Structural_AnimBlueprintImpact.
 * @topic HotReload
 * @topic Structural
 */
/**
 * @begin v1-initial
 * @summary Initial baseline version for Structural_AnimBlueprintImpact.
 * @topic HotReload
 */
class AHR_58_Structural_AnimB : AActor
{
	UPROPERTY()
	int32 VersionTag = 58;
	UFUNCTION()
	int32 Compute(int32 X) const { return X + VersionTag; }
}
/** @end */
/**
 * @begin v2-evolved
 * @parent v1-initial
 * @summary First reload evolution for Structural_AnimBlueprintImpact.
 * @topic HotReload
 */
class AHR_58_Structural_AnimB : AActor
{
	UPROPERTY()
	int32 VersionTag = 158;
	UPROPERTY()
	int32 AddedField = 258;
	UFUNCTION()
	int32 Compute(int32 X) const { return X * 2 + VersionTag + AddedField; }
}
/** @end */
/**
 * @begin v3-final
 * @parent v2-evolved
 * @summary Second reload evolution for Structural_AnimBlueprintImpact.
 * @topic HotReload
 */
class AHR_58_Structural_AnimB : AActor
{
	UPROPERTY()
	int32 VersionTag = 358;
	UPROPERTY()
	int32 AddedField = 458;
	UPROPERTY()
	bool bReloaded = true;
	UFUNCTION()
	int32 Compute(int32 X) const { return bReloaded ? (X * 3 + VersionTag) : AddedField; }
}
/** @end */
/**
 * @begin v2-alt-branch
 * @parent v1-initial
 * @summary Alternate rollback recovery branch for Structural_AnimBlueprintImpact.
 * @topic HotReload
 */
// Intentional rollback branch for Structural_AnimBlueprintImpact
class AHR_58_Structural_AnimB : AActor
{
	UPROPERTY()
	int32 VersionTag = 58;
	UFUNCTION()
	int32 Compute(int32 X) const { return X + VersionTag + 1; }
}
/** @end */
