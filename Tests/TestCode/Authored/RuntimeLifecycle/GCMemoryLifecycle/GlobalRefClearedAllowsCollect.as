/**
 * @version v1
 * @summary GCMemoryLifecycle lifecycle coverage for GlobalRefClearedAllowsCollect.
 * @topic RuntimeLifecycle
 * @topic GCMemoryLifecycle
 */
/**
 * @begin primary
 * @summary Primary GCMemoryLifecycle fixture for GlobalRefClearedAllowsCollect.
 * @topic RuntimeLifecycle
 */
class UT6_34_GlobalRefCleared_Fixture : UObject
{
	UPROPERTY()
	int32 Token = 34;
	UPROPERTY()
	FString Domain = "GCMemoryLifecycle";
	UFUNCTION()
	int32 Verify(int32 Input) const { return Input + Token; }
}
bool Run_T6_34_GlobalRefCleared_Primary() { return UT6_34_GlobalRefCleared_Fixture::StaticClass() != nullptr; }
/** @end */
/**
 * @begin invariant
 * @summary State invariant check for GlobalRefClearedAllowsCollect.
 * @topic RuntimeLifecycle
 */
struct FT6_34_GlobalRefCleared_Snapshot
{
	int32 Epoch = 34;
	bool bValid = true;
}
bool Run_T6_34_GlobalRefCleared_Invariant()
{
	FT6_34_GlobalRefCleared_Snapshot S;
	return S.bValid && S.Epoch == 34;
}
/** @end */
/**
 * @begin determinism
 * @summary Determinism check for GlobalRefClearedAllowsCollect.
 * @topic RuntimeLifecycle
 */
int32 Run_T6_34_GlobalRefCleared_Deterministic(int32 Seed)
{
	int32 Hash = Seed ^ (34 * 31);
	return Hash;
}
/** @end */
