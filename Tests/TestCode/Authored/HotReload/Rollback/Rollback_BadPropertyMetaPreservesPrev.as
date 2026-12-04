/**
 * @version v1
 * @summary HotReload evolution tree for Rollback_BadPropertyMetaPreservesPrev.
 * @topic HotReload
 * @topic Rollback
 */
/**
 * @begin v1-initial
 * @summary Initial baseline version for Rollback_BadPropertyMetaPreservesPrev.
 * @topic HotReload
 */
class AHR_79_Rollback_BadProp : AActor
{
	UPROPERTY()
	int32 VersionTag = 79;
	UFUNCTION()
	int32 Compute(int32 X) const { return X + VersionTag; }
}
/** @end */
/**
 * @begin v2-evolved
 * @parent v1-initial
 * @summary First reload evolution for Rollback_BadPropertyMetaPreservesPrev.
 * @topic HotReload
 */
class AHR_79_Rollback_BadProp : AActor
{
	UPROPERTY()
	int32 VersionTag = 179;
	UPROPERTY()
	int32 AddedField = 279;
	UFUNCTION()
	int32 Compute(int32 X) const { return X * 2 + VersionTag + AddedField; }
}
/** @end */
/**
 * @begin v3-final
 * @parent v2-evolved
 * @summary Second reload evolution for Rollback_BadPropertyMetaPreservesPrev.
 * @topic HotReload
 */
class AHR_79_Rollback_BadProp : AActor
{
	UPROPERTY()
	int32 VersionTag = 379;
	UPROPERTY()
	int32 AddedField = 479;
	UPROPERTY()
	bool bReloaded = true;
	UFUNCTION()
	int32 Compute(int32 X) const { return bReloaded ? (X * 3 + VersionTag) : AddedField; }
}
/** @end */
/**
 * @begin v2-alt-branch
 * @parent v1-initial
 * @summary Alternate rollback recovery branch for Rollback_BadPropertyMetaPreservesPrev.
 * @topic HotReload
 */
// Intentional rollback branch for Rollback_BadPropertyMetaPreservesPrev
class AHR_79_Rollback_BadProp : AActor
{
	UPROPERTY()
	int32 VersionTag = 79;
	UFUNCTION()
	int32 Compute(int32 X) const { return X + VersionTag + 1; }
}
/** @end */
