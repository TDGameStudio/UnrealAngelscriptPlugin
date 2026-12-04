/**
 * @version v1
 * @summary HotReload evolution tree for Rollback_TypeErrorPreservesPrev.
 * @topic HotReload
 * @topic Rollback
 */
/**
 * @begin v1-initial
 * @summary Initial baseline version for Rollback_TypeErrorPreservesPrev.
 * @topic HotReload
 */
class AHR_77_Rollback_TypeErr : AActor
{
	UPROPERTY()
	int32 VersionTag = 77;
	UFUNCTION()
	int32 Compute(int32 X) const { return X + VersionTag; }
}
/** @end */
/**
 * @begin v2-evolved
 * @parent v1-initial
 * @summary First reload evolution for Rollback_TypeErrorPreservesPrev.
 * @topic HotReload
 */
class AHR_77_Rollback_TypeErr : AActor
{
	UPROPERTY()
	int32 VersionTag = 177;
	UPROPERTY()
	int32 AddedField = 277;
	UFUNCTION()
	int32 Compute(int32 X) const { return X * 2 + VersionTag + AddedField; }
}
/** @end */
/**
 * @begin v3-final
 * @parent v2-evolved
 * @summary Second reload evolution for Rollback_TypeErrorPreservesPrev.
 * @topic HotReload
 */
class AHR_77_Rollback_TypeErr : AActor
{
	UPROPERTY()
	int32 VersionTag = 377;
	UPROPERTY()
	int32 AddedField = 477;
	UPROPERTY()
	bool bReloaded = true;
	UFUNCTION()
	int32 Compute(int32 X) const { return bReloaded ? (X * 3 + VersionTag) : AddedField; }
}
/** @end */
/**
 * @begin v2-alt-branch
 * @parent v1-initial
 * @summary Alternate rollback recovery branch for Rollback_TypeErrorPreservesPrev.
 * @topic HotReload
 */
// Intentional rollback branch for Rollback_TypeErrorPreservesPrev
class AHR_77_Rollback_TypeErr : AActor
{
	UPROPERTY()
	int32 VersionTag = 77;
	UFUNCTION()
	int32 Compute(int32 X) const { return X + VersionTag + 1; }
}
/** @end */
