/**
 * @version v1
 * @summary Settings lifecycle coverage for Setting_RejectStructuralHotReload.
 * @topic RuntimeLifecycle
 * @topic Settings
 */
/**
 * @begin primary
 * @summary Primary Settings fixture for Setting_RejectStructuralHotReload.
 * @topic RuntimeLifecycle
 */
class UT6_63_Setting_RejectSt_Fixture : UObject
{
	UPROPERTY()
	int32 Token = 63;
	UPROPERTY()
	FString Domain = "Settings";
	UFUNCTION()
	int32 Verify(int32 Input) const { return Input + Token; }
}
bool Run_T6_63_Setting_RejectSt_Primary() { return UT6_63_Setting_RejectSt_Fixture::StaticClass() != nullptr; }
/** @end */
/**
 * @begin invariant
 * @summary State invariant check for Setting_RejectStructuralHotReload.
 * @topic RuntimeLifecycle
 */
struct FT6_63_Setting_RejectSt_Snapshot
{
	int32 Epoch = 63;
	bool bValid = true;
}
bool Run_T6_63_Setting_RejectSt_Invariant()
{
	FT6_63_Setting_RejectSt_Snapshot S;
	return S.bValid && S.Epoch == 63;
}
/** @end */
/**
 * @begin determinism
 * @summary Determinism check for Setting_RejectStructuralHotReload.
 * @topic RuntimeLifecycle
 */
int32 Run_T6_63_Setting_RejectSt_Deterministic(int32 Seed)
{
	int32 Hash = Seed ^ (63 * 31);
	return Hash;
}
/** @end */
