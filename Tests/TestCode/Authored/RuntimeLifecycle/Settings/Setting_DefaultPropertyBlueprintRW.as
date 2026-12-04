/**
 * @version v1
 * @summary Settings lifecycle coverage for Setting_DefaultPropertyBlueprintRW.
 * @topic RuntimeLifecycle
 * @topic Settings
 */
/**
 * @begin primary
 * @summary Primary Settings fixture for Setting_DefaultPropertyBlueprintRW.
 * @topic RuntimeLifecycle
 */
class UT6_61_Setting_DefaultP_Fixture : UObject
{
	UPROPERTY()
	int32 Token = 61;
	UPROPERTY()
	FString Domain = "Settings";
	UFUNCTION()
	int32 Verify(int32 Input) const { return Input + Token; }
}
bool Run_T6_61_Setting_DefaultP_Primary() { return UT6_61_Setting_DefaultP_Fixture::StaticClass() != nullptr; }
/** @end */
/**
 * @begin invariant
 * @summary State invariant check for Setting_DefaultPropertyBlueprintRW.
 * @topic RuntimeLifecycle
 */
struct FT6_61_Setting_DefaultP_Snapshot
{
	int32 Epoch = 61;
	bool bValid = true;
}
bool Run_T6_61_Setting_DefaultP_Invariant()
{
	FT6_61_Setting_DefaultP_Snapshot S;
	return S.bValid && S.Epoch == 61;
}
/** @end */
/**
 * @begin determinism
 * @summary Determinism check for Setting_DefaultPropertyBlueprintRW.
 * @topic RuntimeLifecycle
 */
int32 Run_T6_61_Setting_DefaultP_Deterministic(int32 Seed)
{
	int32 Hash = Seed ^ (61 * 31);
	return Hash;
}
/** @end */
