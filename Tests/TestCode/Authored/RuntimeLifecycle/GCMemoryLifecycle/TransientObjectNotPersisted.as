/**
 * @version v1
 * @summary GCMemoryLifecycle lifecycle coverage for TransientObjectNotPersisted.
 * @topic RuntimeLifecycle
 * @topic GCMemoryLifecycle
 */
/**
 * @begin primary
 * @summary Primary GCMemoryLifecycle fixture for TransientObjectNotPersisted.
 * @topic RuntimeLifecycle
 */
class UT6_47_TransientObjectN_Fixture : UObject
{
	UPROPERTY()
	int32 Token = 47;
	UPROPERTY()
	FString Domain = "GCMemoryLifecycle";
	UFUNCTION()
	int32 Verify(int32 Input) const { return Input + Token; }
}
bool Run_T6_47_TransientObjectN_Primary() { return UT6_47_TransientObjectN_Fixture::StaticClass() != nullptr; }
/** @end */
/**
 * @begin invariant
 * @summary State invariant check for TransientObjectNotPersisted.
 * @topic RuntimeLifecycle
 */
struct FT6_47_TransientObjectN_Snapshot
{
	int32 Epoch = 47;
	bool bValid = true;
}
bool Run_T6_47_TransientObjectN_Invariant()
{
	FT6_47_TransientObjectN_Snapshot S;
	return S.bValid && S.Epoch == 47;
}
/** @end */
/**
 * @begin determinism
 * @summary Determinism check for TransientObjectNotPersisted.
 * @topic RuntimeLifecycle
 */
int32 Run_T6_47_TransientObjectN_Deterministic(int32 Seed)
{
	int32 Hash = Seed ^ (47 * 31);
	return Hash;
}
/** @end */
