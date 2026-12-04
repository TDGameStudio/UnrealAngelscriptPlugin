/**
 * @version v1
 * @summary HotReload evolution tree for Rollback_SyntaxErrorPreservesPrev.
 * @topic HotReload
 * @topic Rollback
 */
/**
 * @begin v1-initial
 * @summary Initial baseline version for Rollback_SyntaxErrorPreservesPrev.
 * @topic HotReload
 */
class AHR_76_Rollback_SyntaxE : AActor
{
	UPROPERTY()
	int32 VersionTag = 76;
	UFUNCTION()
	int32 Compute(int32 X) const { return X + VersionTag; }
}
/** @end */
/**
 * @begin v2-evolved
 * @parent v1-initial
 * @summary First reload evolution for Rollback_SyntaxErrorPreservesPrev.
 * @topic HotReload
 */
class AHR_76_Rollback_SyntaxE : AActor
{
	UPROPERTY()
	int32 VersionTag = 176;
	UPROPERTY()
	int32 AddedField = 276;
	UFUNCTION()
	int32 Compute(int32 X) const { return X * 2 + VersionTag + AddedField; }
}
/** @end */
/**
 * @begin v3-final
 * @parent v2-evolved
 * @summary Second reload evolution for Rollback_SyntaxErrorPreservesPrev.
 * @topic HotReload
 */
class AHR_76_Rollback_SyntaxE : AActor
{
	UPROPERTY()
	int32 VersionTag = 376;
	UPROPERTY()
	int32 AddedField = 476;
	UPROPERTY()
	bool bReloaded = true;
	UFUNCTION()
	int32 Compute(int32 X) const { return bReloaded ? (X * 3 + VersionTag) : AddedField; }
}
/** @end */
/**
 * @begin v2-alt-branch
 * @parent v1-initial
 * @summary Alternate rollback recovery branch for Rollback_SyntaxErrorPreservesPrev.
 * @topic HotReload
 */
// Intentional rollback branch for Rollback_SyntaxErrorPreservesPrev
class AHR_76_Rollback_SyntaxE : AActor
{
	UPROPERTY()
	int32 VersionTag = 76;
	UFUNCTION()
	int32 Compute(int32 X) const { return X + VersionTag + 1; }
}
/** @end */
