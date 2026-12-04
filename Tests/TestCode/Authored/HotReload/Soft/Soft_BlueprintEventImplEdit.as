/**
 * @version v1
 * @summary HotReload evolution tree for Soft_BlueprintEventImplEdit.
 * @topic HotReload
 * @topic Soft
 */
/**
 * @begin v1-initial
 * @summary Initial baseline version for Soft_BlueprintEventImplEdit.
 * @topic HotReload
 */
class AHR_17_Soft_BlueprintEv : AActor
{
	UPROPERTY()
	int32 VersionTag = 17;
	UFUNCTION()
	int32 Compute(int32 X) const { return X + VersionTag; }
}
/** @end */
/**
 * @begin v2-evolved
 * @parent v1-initial
 * @summary First reload evolution for Soft_BlueprintEventImplEdit.
 * @topic HotReload
 */
class AHR_17_Soft_BlueprintEv : AActor
{
	UPROPERTY()
	int32 VersionTag = 117;
	UPROPERTY()
	int32 AddedField = 217;
	UFUNCTION()
	int32 Compute(int32 X) const { return X * 2 + VersionTag + AddedField; }
}
/** @end */
/**
 * @begin v3-final
 * @parent v2-evolved
 * @summary Second reload evolution for Soft_BlueprintEventImplEdit.
 * @topic HotReload
 */
class AHR_17_Soft_BlueprintEv : AActor
{
	UPROPERTY()
	int32 VersionTag = 317;
	UPROPERTY()
	int32 AddedField = 417;
	UPROPERTY()
	bool bReloaded = true;
	UFUNCTION()
	int32 Compute(int32 X) const { return bReloaded ? (X * 3 + VersionTag) : AddedField; }
}
/** @end */
/**
 * @begin v2-alt-branch
 * @parent v1-initial
 * @summary Alternate rollback recovery branch for Soft_BlueprintEventImplEdit.
 * @topic HotReload
 */
// Intentional rollback branch for Soft_BlueprintEventImplEdit
class AHR_17_Soft_BlueprintEv : AActor
{
	UPROPERTY()
	int32 VersionTag = 17;
	UFUNCTION()
	int32 Compute(int32 X) const { return X + VersionTag + 1; }
}
/** @end */
