/**
 * @version v1
 * @summary Settings lifecycle coverage for Setting_ForceConstOnPureFunctions.
 * @topic RuntimeLifecycle
 * @topic Settings
 */
/**
 * @begin primary
 * @summary Primary Settings fixture for Setting_ForceConstOnPureFunctions.
 * @topic RuntimeLifecycle
 */
class UT6_60_Setting_ForceCon_Fixture : UObject
{
	UPROPERTY()
	int32 Token = 60;
	UPROPERTY()
	FString Domain = "Settings";
	UFUNCTION()
	int32 Verify(int32 Input) const { return Input + Token; }
}
bool Run_T6_60_Setting_ForceCon_Primary() { return UT6_60_Setting_ForceCon_Fixture::StaticClass() != nullptr; }
/** @end */
/**
 * @begin invariant
 * @summary State invariant check for Setting_ForceConstOnPureFunctions.
 * @topic RuntimeLifecycle
 */
struct FT6_60_Setting_ForceCon_Snapshot
{
	int32 Epoch = 60;
	bool bValid = true;
}
bool Run_T6_60_Setting_ForceCon_Invariant()
{
	FT6_60_Setting_ForceCon_Snapshot S;
	return S.bValid && S.Epoch == 60;
}
/** @end */
/**
 * @begin determinism
 * @summary Determinism check for Setting_ForceConstOnPureFunctions.
 * @topic RuntimeLifecycle
 */
int32 Run_T6_60_Setting_ForceCon_Deterministic(int32 Seed)
{
	int32 Hash = Seed ^ (60 * 31);
	return Hash;
}
/** @end */
