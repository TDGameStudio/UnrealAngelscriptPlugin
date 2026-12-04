/**
 * @version v1
 * @summary HotReload evolution tree for Soft_HelperCallSwapped.
 * @topic HotReload
 * @topic Soft
 */
/**
 * @begin v1-initial
 * @summary Initial baseline version for Soft_HelperCallSwapped.
 * @topic HotReload
 */
class AHR_6_Soft_HelperCallS : AActor
{
	UPROPERTY()
	int32 VersionTag = 6;
	UFUNCTION()
	int32 Compute(int32 X) const { return X + VersionTag; }
}
/** @end */
/**
 * @begin v2-evolved
 * @parent v1-initial
 * @summary First reload evolution for Soft_HelperCallSwapped.
 * @topic HotReload
 */
class AHR_6_Soft_HelperCallS : AActor
{
	UPROPERTY()
	int32 VersionTag = 106;
	UPROPERTY()
	int32 AddedField = 206;
	UFUNCTION()
	int32 Compute(int32 X) const { return X * 2 + VersionTag + AddedField; }
}
/** @end */
/**
 * @begin v3-final
 * @parent v2-evolved
 * @summary Second reload evolution for Soft_HelperCallSwapped.
 * @topic HotReload
 */
class AHR_6_Soft_HelperCallS : AActor
{
	UPROPERTY()
	int32 VersionTag = 306;
	UPROPERTY()
	int32 AddedField = 406;
	UPROPERTY()
	bool bReloaded = true;
	UFUNCTION()
	int32 Compute(int32 X) const { return bReloaded ? (X * 3 + VersionTag) : AddedField; }
}
/** @end */
/**
 * @begin v2-alt-branch
 * @parent v1-initial
 * @summary Alternate rollback recovery branch for Soft_HelperCallSwapped.
 * @topic HotReload
 */
// Intentional rollback branch for Soft_HelperCallSwapped
class AHR_6_Soft_HelperCallS : AActor
{
	UPROPERTY()
	int32 VersionTag = 6;
	UFUNCTION()
	int32 Compute(int32 X) const { return X + VersionTag + 1; }
}
/** @end */
