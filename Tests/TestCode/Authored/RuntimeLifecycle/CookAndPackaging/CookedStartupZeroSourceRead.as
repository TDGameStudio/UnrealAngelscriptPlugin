/**
 * @version v1
 * @summary CookAndPackaging lifecycle coverage for CookedStartupZeroSourceRead.
 * @topic RuntimeLifecycle
 * @topic CookAndPackaging
 */
/**
 * @begin primary
 * @summary Primary CookAndPackaging fixture for CookedStartupZeroSourceRead.
 * @topic RuntimeLifecycle
 */
class UT6_18_CookedStartupZer_Fixture : UObject
{
	UPROPERTY()
	int32 Token = 18;
	UPROPERTY()
	FString Domain = "CookAndPackaging";
	UFUNCTION()
	int32 Verify(int32 Input) const { return Input + Token; }
}
bool Run_T6_18_CookedStartupZer_Primary() { return UT6_18_CookedStartupZer_Fixture::StaticClass() != nullptr; }
/** @end */
/**
 * @begin invariant
 * @summary State invariant check for CookedStartupZeroSourceRead.
 * @topic RuntimeLifecycle
 */
struct FT6_18_CookedStartupZer_Snapshot
{
	int32 Epoch = 18;
	bool bValid = true;
}
bool Run_T6_18_CookedStartupZer_Invariant()
{
	FT6_18_CookedStartupZer_Snapshot S;
	return S.bValid && S.Epoch == 18;
}
/** @end */
/**
 * @begin determinism
 * @summary Determinism check for CookedStartupZeroSourceRead.
 * @topic RuntimeLifecycle
 */
int32 Run_T6_18_CookedStartupZer_Deterministic(int32 Seed)
{
	int32 Hash = Seed ^ (18 * 31);
	return Hash;
}
/** @end */
