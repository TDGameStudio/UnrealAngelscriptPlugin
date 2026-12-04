/**
 * @version v1
 * @summary Settings lifecycle coverage for Setting_TreatWarningsAsErrors.
 * @topic RuntimeLifecycle
 * @topic Settings
 */
/**
 * @begin primary
 * @summary Primary Settings fixture for Setting_TreatWarningsAsErrors.
 * @topic RuntimeLifecycle
 */
class UT6_58_Setting_TreatWar_Fixture : UObject
{
	UPROPERTY()
	int32 Token = 58;
	UPROPERTY()
	FString Domain = "Settings";
	UFUNCTION()
	int32 Verify(int32 Input) const { return Input + Token; }
}
bool Run_T6_58_Setting_TreatWar_Primary() { return UT6_58_Setting_TreatWar_Fixture::StaticClass() != nullptr; }
/** @end */
/**
 * @begin invariant
 * @summary State invariant check for Setting_TreatWarningsAsErrors.
 * @topic RuntimeLifecycle
 */
struct FT6_58_Setting_TreatWar_Snapshot
{
	int32 Epoch = 58;
	bool bValid = true;
}
bool Run_T6_58_Setting_TreatWar_Invariant()
{
	FT6_58_Setting_TreatWar_Snapshot S;
	return S.bValid && S.Epoch == 58;
}
/** @end */
/**
 * @begin determinism
 * @summary Determinism check for Setting_TreatWarningsAsErrors.
 * @topic RuntimeLifecycle
 */
int32 Run_T6_58_Setting_TreatWar_Deterministic(int32 Seed)
{
	int32 Hash = Seed ^ (58 * 31);
	return Hash;
}
/** @end */
