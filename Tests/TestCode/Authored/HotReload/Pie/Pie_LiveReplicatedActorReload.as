/**
 * @version v1
 * @summary HotReload evolution tree for Pie_LiveReplicatedActorReload.
 * @topic HotReload
 * @topic Pie
 */
/**
 * @begin v1-initial
 * @summary Initial baseline version for Pie_LiveReplicatedActorReload.
 * @topic HotReload
 */
class AHR_74_Pie_LiveReplicat : AActor
{
	UPROPERTY()
	int32 VersionTag = 74;
	UFUNCTION()
	int32 Compute(int32 X) const { return X + VersionTag; }
}
/** @end */
/**
 * @begin v2-evolved
 * @parent v1-initial
 * @summary First reload evolution for Pie_LiveReplicatedActorReload.
 * @topic HotReload
 */
class AHR_74_Pie_LiveReplicat : AActor
{
	UPROPERTY()
	int32 VersionTag = 174;
	UPROPERTY()
	int32 AddedField = 274;
	UFUNCTION()
	int32 Compute(int32 X) const { return X * 2 + VersionTag + AddedField; }
}
/** @end */
/**
 * @begin v3-final
 * @parent v2-evolved
 * @summary Second reload evolution for Pie_LiveReplicatedActorReload.
 * @topic HotReload
 */
class AHR_74_Pie_LiveReplicat : AActor
{
	UPROPERTY()
	int32 VersionTag = 374;
	UPROPERTY()
	int32 AddedField = 474;
	UPROPERTY()
	bool bReloaded = true;
	UFUNCTION()
	int32 Compute(int32 X) const { return bReloaded ? (X * 3 + VersionTag) : AddedField; }
}
/** @end */
/**
 * @begin v2-alt-branch
 * @parent v1-initial
 * @summary Alternate rollback recovery branch for Pie_LiveReplicatedActorReload.
 * @topic HotReload
 */
// Intentional rollback branch for Pie_LiveReplicatedActorReload
class AHR_74_Pie_LiveReplicat : AActor
{
	UPROPERTY()
	int32 VersionTag = 74;
	UFUNCTION()
	int32 Compute(int32 X) const { return X + VersionTag + 1; }
}
/** @end */
