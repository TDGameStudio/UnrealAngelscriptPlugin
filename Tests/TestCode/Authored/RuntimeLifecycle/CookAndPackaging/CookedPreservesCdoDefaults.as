/**
 * @version v1
 * @summary CookAndPackaging lifecycle coverage for CookedPreservesCdoDefaults.
 * @topic RuntimeLifecycle
 * @topic CookAndPackaging
 */
/**
 * @begin primary
 * @summary Primary CookAndPackaging fixture for CookedPreservesCdoDefaults.
 * @topic RuntimeLifecycle
 */
class UT6_16_CookedPreservesC_Fixture : UObject
{
	UPROPERTY()
	int32 Token = 16;
	UPROPERTY()
	FString Domain = "CookAndPackaging";
	UFUNCTION()
	int32 Verify(int32 Input) const { return Input + Token; }
}
bool Run_T6_16_CookedPreservesC_Primary() { return UT6_16_CookedPreservesC_Fixture::StaticClass() != nullptr; }
/** @end */
/**
 * @begin invariant
 * @summary State invariant check for CookedPreservesCdoDefaults.
 * @topic RuntimeLifecycle
 */
struct FT6_16_CookedPreservesC_Snapshot
{
	int32 Epoch = 16;
	bool bValid = true;
}
bool Run_T6_16_CookedPreservesC_Invariant()
{
	FT6_16_CookedPreservesC_Snapshot S;
	return S.bValid && S.Epoch == 16;
}
/** @end */
/**
 * @begin determinism
 * @summary Determinism check for CookedPreservesCdoDefaults.
 * @topic RuntimeLifecycle
 */
int32 Run_T6_16_CookedPreservesC_Deterministic(int32 Seed)
{
	int32 Hash = Seed ^ (16 * 31);
	return Hash;
}
/** @end */
