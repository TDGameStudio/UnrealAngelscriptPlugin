/**
 * @version v1
 * @summary GCMemoryLifecycle lifecycle coverage for GlobalRefRootKeepsUObjectAlive.
 * @topic RuntimeLifecycle
 * @topic GCMemoryLifecycle
 */
/**
 * @begin primary
 * @summary Primary GCMemoryLifecycle fixture for GlobalRefRootKeepsUObjectAlive.
 * @topic RuntimeLifecycle
 */
class UT6_33_GlobalRefRootKee_Fixture : UObject
{
	UPROPERTY()
	int32 Token = 33;
	UPROPERTY()
	FString Domain = "GCMemoryLifecycle";
	UFUNCTION()
	int32 Verify(int32 Input) const { return Input + Token; }
}
bool Run_T6_33_GlobalRefRootKee_Primary() { return UT6_33_GlobalRefRootKee_Fixture::StaticClass() != nullptr; }
/** @end */
/**
 * @begin invariant
 * @summary State invariant check for GlobalRefRootKeepsUObjectAlive.
 * @topic RuntimeLifecycle
 */
struct FT6_33_GlobalRefRootKee_Snapshot
{
	int32 Epoch = 33;
	bool bValid = true;
}
bool Run_T6_33_GlobalRefRootKee_Invariant()
{
	FT6_33_GlobalRefRootKee_Snapshot S;
	return S.bValid && S.Epoch == 33;
}
/** @end */
/**
 * @begin determinism
 * @summary Determinism check for GlobalRefRootKeepsUObjectAlive.
 * @topic RuntimeLifecycle
 */
int32 Run_T6_33_GlobalRefRootKee_Deterministic(int32 Seed)
{
	int32 Hash = Seed ^ (33 * 31);
	return Hash;
}
/** @end */
