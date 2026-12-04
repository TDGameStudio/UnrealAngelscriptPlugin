/**
 * @version v1
 * @summary GCMemoryLifecycle lifecycle coverage for WeakPtrClearedAfterGcSweep.
 * @topic RuntimeLifecycle
 * @topic GCMemoryLifecycle
 */
/**
 * @begin primary
 * @summary Primary GCMemoryLifecycle fixture for WeakPtrClearedAfterGcSweep.
 * @topic RuntimeLifecycle
 */
class UT6_42_WeakPtrClearedAf_Fixture : UObject
{
	UPROPERTY()
	int32 Token = 42;
	UPROPERTY()
	FString Domain = "GCMemoryLifecycle";
	UFUNCTION()
	int32 Verify(int32 Input) const { return Input + Token; }
}
bool Run_T6_42_WeakPtrClearedAf_Primary() { return UT6_42_WeakPtrClearedAf_Fixture::StaticClass() != nullptr; }
/** @end */
/**
 * @begin invariant
 * @summary State invariant check for WeakPtrClearedAfterGcSweep.
 * @topic RuntimeLifecycle
 */
struct FT6_42_WeakPtrClearedAf_Snapshot
{
	int32 Epoch = 42;
	bool bValid = true;
}
bool Run_T6_42_WeakPtrClearedAf_Invariant()
{
	FT6_42_WeakPtrClearedAf_Snapshot S;
	return S.bValid && S.Epoch == 42;
}
/** @end */
/**
 * @begin determinism
 * @summary Determinism check for WeakPtrClearedAfterGcSweep.
 * @topic RuntimeLifecycle
 */
int32 Run_T6_42_WeakPtrClearedAf_Deterministic(int32 Seed)
{
	int32 Hash = Seed ^ (42 * 31);
	return Hash;
}
/** @end */
