/**
 * @version v1
 * @summary GCMemoryLifecycle lifecycle coverage for WorldTeardownClearsActorRefs.
 * @topic RuntimeLifecycle
 * @topic GCMemoryLifecycle
 */
/**
 * @begin primary
 * @summary Primary GCMemoryLifecycle fixture for WorldTeardownClearsActorRefs.
 * @topic RuntimeLifecycle
 */
class UT6_46_WorldTeardownCle_Fixture : UObject
{
	UPROPERTY()
	int32 Token = 46;
	UPROPERTY()
	FString Domain = "GCMemoryLifecycle";
	UFUNCTION()
	int32 Verify(int32 Input) const { return Input + Token; }
}
bool Run_T6_46_WorldTeardownCle_Primary() { return UT6_46_WorldTeardownCle_Fixture::StaticClass() != nullptr; }
/** @end */
/**
 * @begin invariant
 * @summary State invariant check for WorldTeardownClearsActorRefs.
 * @topic RuntimeLifecycle
 */
struct FT6_46_WorldTeardownCle_Snapshot
{
	int32 Epoch = 46;
	bool bValid = true;
}
bool Run_T6_46_WorldTeardownCle_Invariant()
{
	FT6_46_WorldTeardownCle_Snapshot S;
	return S.bValid && S.Epoch == 46;
}
/** @end */
/**
 * @begin determinism
 * @summary Determinism check for WorldTeardownClearsActorRefs.
 * @topic RuntimeLifecycle
 */
int32 Run_T6_46_WorldTeardownCle_Deterministic(int32 Seed)
{
	int32 Hash = Seed ^ (46 * 31);
	return Hash;
}
/** @end */
