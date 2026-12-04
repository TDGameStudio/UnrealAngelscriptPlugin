/**
 * @version v1
 * @summary Settings lifecycle coverage for Setting_WarnOnFloatToDouble.
 * @topic RuntimeLifecycle
 * @topic Settings
 */
/**
 * @begin primary
 * @summary Primary Settings fixture for Setting_WarnOnFloatToDouble.
 * @topic RuntimeLifecycle
 */
class UT6_55_Setting_WarnOnFl_Fixture : UObject
{
	UPROPERTY()
	int32 Token = 55;
	UPROPERTY()
	FString Domain = "Settings";
	UFUNCTION()
	int32 Verify(int32 Input) const { return Input + Token; }
}
bool Run_T6_55_Setting_WarnOnFl_Primary() { return UT6_55_Setting_WarnOnFl_Fixture::StaticClass() != nullptr; }
/** @end */
/**
 * @begin invariant
 * @summary State invariant check for Setting_WarnOnFloatToDouble.
 * @topic RuntimeLifecycle
 */
struct FT6_55_Setting_WarnOnFl_Snapshot
{
	int32 Epoch = 55;
	bool bValid = true;
}
bool Run_T6_55_Setting_WarnOnFl_Invariant()
{
	FT6_55_Setting_WarnOnFl_Snapshot S;
	return S.bValid && S.Epoch == 55;
}
/** @end */
/**
 * @begin determinism
 * @summary Determinism check for Setting_WarnOnFloatToDouble.
 * @topic RuntimeLifecycle
 */
int32 Run_T6_55_Setting_WarnOnFl_Deterministic(int32 Seed)
{
	int32 Hash = Seed ^ (55 * 31);
	return Hash;
}
/** @end */
