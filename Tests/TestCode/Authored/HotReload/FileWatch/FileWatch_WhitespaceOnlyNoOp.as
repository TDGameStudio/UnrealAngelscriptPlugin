/**
 * @version v1
 * @summary HotReload evolution tree for FileWatch_WhitespaceOnlyNoOp.
 * @topic HotReload
 * @topic FileWatch
 */
/**
 * @begin v1-initial
 * @summary Initial baseline version for FileWatch_WhitespaceOnlyNoOp.
 * @topic HotReload
 */
class AHR_92_FileWatch_Whites : AActor
{
	UPROPERTY()
	int32 VersionTag = 92;
	UFUNCTION()
	int32 Compute(int32 X) const { return X + VersionTag; }
}
/** @end */
/**
 * @begin v2-evolved
 * @parent v1-initial
 * @summary First reload evolution for FileWatch_WhitespaceOnlyNoOp.
 * @topic HotReload
 */
class AHR_92_FileWatch_Whites : AActor
{
	UPROPERTY()
	int32 VersionTag = 192;
	UPROPERTY()
	int32 AddedField = 292;
	UFUNCTION()
	int32 Compute(int32 X) const { return X * 2 + VersionTag + AddedField; }
}
/** @end */
/**
 * @begin v3-final
 * @parent v2-evolved
 * @summary Second reload evolution for FileWatch_WhitespaceOnlyNoOp.
 * @topic HotReload
 */
class AHR_92_FileWatch_Whites : AActor
{
	UPROPERTY()
	int32 VersionTag = 392;
	UPROPERTY()
	int32 AddedField = 492;
	UPROPERTY()
	bool bReloaded = true;
	UFUNCTION()
	int32 Compute(int32 X) const { return bReloaded ? (X * 3 + VersionTag) : AddedField; }
}
/** @end */
/**
 * @begin v2-alt-branch
 * @parent v1-initial
 * @summary Alternate rollback recovery branch for FileWatch_WhitespaceOnlyNoOp.
 * @topic HotReload
 */
// Intentional rollback branch for FileWatch_WhitespaceOnlyNoOp
class AHR_92_FileWatch_Whites : AActor
{
	UPROPERTY()
	int32 VersionTag = 92;
	UFUNCTION()
	int32 Compute(int32 X) const { return X + VersionTag + 1; }
}
/** @end */
