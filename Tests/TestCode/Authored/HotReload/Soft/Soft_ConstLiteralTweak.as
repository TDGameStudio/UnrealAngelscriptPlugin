/**
 * @version v1
 * @summary HotReload evolution tree for Soft_ConstLiteralTweak.
 * @topic HotReload
 * @topic Soft
 */
/**
 * @begin v1-initial
 * @summary Initial baseline version for Soft_ConstLiteralTweak.
 * @topic HotReload
 */
class AHR_3_Soft_ConstLitera : AActor
{
	UPROPERTY()
	int32 VersionTag = 3;
	UFUNCTION()
	int32 Compute(int32 X) const { return X + VersionTag; }
}
/** @end */
/**
 * @begin v2-evolved
 * @parent v1-initial
 * @summary First reload evolution for Soft_ConstLiteralTweak.
 * @topic HotReload
 */
class AHR_3_Soft_ConstLitera : AActor
{
	UPROPERTY()
	int32 VersionTag = 103;
	UPROPERTY()
	int32 AddedField = 203;
	UFUNCTION()
	int32 Compute(int32 X) const { return X * 2 + VersionTag + AddedField; }
}
/** @end */
/**
 * @begin v3-final
 * @parent v2-evolved
 * @summary Second reload evolution for Soft_ConstLiteralTweak.
 * @topic HotReload
 */
class AHR_3_Soft_ConstLitera : AActor
{
	UPROPERTY()
	int32 VersionTag = 303;
	UPROPERTY()
	int32 AddedField = 403;
	UPROPERTY()
	bool bReloaded = true;
	UFUNCTION()
	int32 Compute(int32 X) const { return bReloaded ? (X * 3 + VersionTag) : AddedField; }
}
/** @end */
/**
 * @begin v2-alt-branch
 * @parent v1-initial
 * @summary Alternate rollback recovery branch for Soft_ConstLiteralTweak.
 * @topic HotReload
 */
// Intentional rollback branch for Soft_ConstLiteralTweak
class AHR_3_Soft_ConstLitera : AActor
{
	UPROPERTY()
	int32 VersionTag = 3;
	UFUNCTION()
	int32 Compute(int32 X) const { return X + VersionTag + 1; }
}
/** @end */
