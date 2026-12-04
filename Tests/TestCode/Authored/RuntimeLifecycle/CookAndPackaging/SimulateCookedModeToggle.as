/**
 * @version v1
 * @summary CookAndPackaging lifecycle coverage for SimulateCookedModeToggle.
 * @topic RuntimeLifecycle
 * @topic CookAndPackaging
 */
/**
 * @begin primary
 * @summary Primary CookAndPackaging fixture for SimulateCookedModeToggle.
 * @topic RuntimeLifecycle
 */
class UT6_3_SimulateCookedMo_Fixture : UObject
{
	UPROPERTY()
	int32 Token = 3;
	UPROPERTY()
	FString Domain = "CookAndPackaging";
	UFUNCTION()
	int32 Verify(int32 Input) const { return Input + Token; }
}
bool Run_T6_3_SimulateCookedMo_Primary() { return UT6_3_SimulateCookedMo_Fixture::StaticClass() != nullptr; }
/** @end */
/**
 * @begin invariant
 * @summary State invariant check for SimulateCookedModeToggle.
 * @topic RuntimeLifecycle
 */
struct FT6_3_SimulateCookedMo_Snapshot
{
	int32 Epoch = 3;
	bool bValid = true;
}
bool Run_T6_3_SimulateCookedMo_Invariant()
{
	FT6_3_SimulateCookedMo_Snapshot S;
	return S.bValid && S.Epoch == 3;
}
/** @end */
/**
 * @begin determinism
 * @summary Determinism check for SimulateCookedModeToggle.
 * @topic RuntimeLifecycle
 */
int32 Run_T6_3_SimulateCookedMo_Deterministic(int32 Seed)
{
	int32 Hash = Seed ^ (3 * 31);
	return Hash;
}
/** @end */
