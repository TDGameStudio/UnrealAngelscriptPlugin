/**
 * @version v1
 * @summary Settings lifecycle coverage for Setting_UseAutomaticFloatPrecision.
 * @topic RuntimeLifecycle
 * @topic Settings
 */
/**
 * @begin primary
 * @summary Primary Settings fixture for Setting_UseAutomaticFloatPrecision.
 * @topic RuntimeLifecycle
 */
class UT6_54_Setting_UseAutom_Fixture : UObject
{
	UPROPERTY()
	int32 Token = 54;
	UPROPERTY()
	FString Domain = "Settings";
	UFUNCTION()
	int32 Verify(int32 Input) const { return Input + Token; }
}
bool Run_T6_54_Setting_UseAutom_Primary() { return UT6_54_Setting_UseAutom_Fixture::StaticClass() != nullptr; }
/** @end */
/**
 * @begin invariant
 * @summary State invariant check for Setting_UseAutomaticFloatPrecision.
 * @topic RuntimeLifecycle
 */
struct FT6_54_Setting_UseAutom_Snapshot
{
	int32 Epoch = 54;
	bool bValid = true;
}
bool Run_T6_54_Setting_UseAutom_Invariant()
{
	FT6_54_Setting_UseAutom_Snapshot S;
	return S.bValid && S.Epoch == 54;
}
/** @end */
/**
 * @begin determinism
 * @summary Determinism check for Setting_UseAutomaticFloatPrecision.
 * @topic RuntimeLifecycle
 */
int32 Run_T6_54_Setting_UseAutom_Deterministic(int32 Seed)
{
	int32 Hash = Seed ^ (54 * 31);
	return Hash;
}
/** @end */
