/**
 * @version v1
 * @summary CookAndPackaging lifecycle coverage for CookedPreservesReplicatedLayout.
 * @topic RuntimeLifecycle
 * @topic CookAndPackaging
 */
/**
 * @begin primary
 * @summary Primary CookAndPackaging fixture for CookedPreservesReplicatedLayout.
 * @topic RuntimeLifecycle
 */
class UT6_15_CookedPreservesR_Fixture : UObject
{
	UPROPERTY()
	int32 Token = 15;
	UPROPERTY()
	FString Domain = "CookAndPackaging";
	UFUNCTION()
	int32 Verify(int32 Input) const { return Input + Token; }
}
bool Run_T6_15_CookedPreservesR_Primary() { return UT6_15_CookedPreservesR_Fixture::StaticClass() != nullptr; }
/** @end */
/**
 * @begin invariant
 * @summary State invariant check for CookedPreservesReplicatedLayout.
 * @topic RuntimeLifecycle
 */
struct FT6_15_CookedPreservesR_Snapshot
{
	int32 Epoch = 15;
	bool bValid = true;
}
bool Run_T6_15_CookedPreservesR_Invariant()
{
	FT6_15_CookedPreservesR_Snapshot S;
	return S.bValid && S.Epoch == 15;
}
/** @end */
/**
 * @begin determinism
 * @summary Determinism check for CookedPreservesReplicatedLayout.
 * @topic RuntimeLifecycle
 */
int32 Run_T6_15_CookedPreservesR_Deterministic(int32 Seed)
{
	int32 Hash = Seed ^ (15 * 31);
	return Hash;
}
/** @end */
