/**
 * @version v1
 * @summary HotReload evolution tree for Structural_ScriptSizeLimitGuard.
 * @topic HotReload
 * @topic Structural
 */
/**
 * @begin v1-initial
 * @summary Initial baseline version for Structural_ScriptSizeLimitGuard.
 * @topic HotReload
 */
class AHR_64_Structural_Scrip : AActor
{
	UPROPERTY()
	int32 VersionTag = 64;
	UFUNCTION()
	int32 Compute(int32 X) const { return X + VersionTag; }
}
/** @end */
/**
 * @begin v2-evolved
 * @parent v1-initial
 * @summary First reload evolution for Structural_ScriptSizeLimitGuard.
 * @topic HotReload
 */
class AHR_64_Structural_Scrip : AActor
{
	UPROPERTY()
	int32 VersionTag = 164;
	UPROPERTY()
	int32 AddedField = 264;
	UFUNCTION()
	int32 Compute(int32 X) const { return X * 2 + VersionTag + AddedField; }
}
/** @end */
/**
 * @begin v3-final
 * @parent v2-evolved
 * @summary Second reload evolution for Structural_ScriptSizeLimitGuard.
 * @topic HotReload
 */
class AHR_64_Structural_Scrip : AActor
{
	UPROPERTY()
	int32 VersionTag = 364;
	UPROPERTY()
	int32 AddedField = 464;
	UPROPERTY()
	bool bReloaded = true;
	UFUNCTION()
	int32 Compute(int32 X) const { return bReloaded ? (X * 3 + VersionTag) : AddedField; }
}
/** @end */
/**
 * @begin v2-alt-branch
 * @parent v1-initial
 * @summary Alternate rollback recovery branch for Structural_ScriptSizeLimitGuard.
 * @topic HotReload
 */
// Intentional rollback branch for Structural_ScriptSizeLimitGuard
class AHR_64_Structural_Scrip : AActor
{
	UPROPERTY()
	int32 VersionTag = 64;
	UFUNCTION()
	int32 Compute(int32 X) const { return X + VersionTag + 1; }
}
/** @end */
