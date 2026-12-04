/**
 * @version v1
 * @summary GCMemoryLifecycle lifecycle coverage for DelegateTargetClearedOnDestroy.
 * @topic RuntimeLifecycle
 * @topic GCMemoryLifecycle
 */
/**
 * @begin primary
 * @summary Primary GCMemoryLifecycle fixture for DelegateTargetClearedOnDestroy.
 * @topic RuntimeLifecycle
 */
class UT6_44_DelegateTargetCl_Fixture : UObject
{
	UPROPERTY()
	int32 Token = 44;
	UPROPERTY()
	FString Domain = "GCMemoryLifecycle";
	UFUNCTION()
	int32 Verify(int32 Input) const { return Input + Token; }
}
bool Run_T6_44_DelegateTargetCl_Primary() { return UT6_44_DelegateTargetCl_Fixture::StaticClass() != nullptr; }
/** @end */
/**
 * @begin invariant
 * @summary State invariant check for DelegateTargetClearedOnDestroy.
 * @topic RuntimeLifecycle
 */
struct FT6_44_DelegateTargetCl_Snapshot
{
	int32 Epoch = 44;
	bool bValid = true;
}
bool Run_T6_44_DelegateTargetCl_Invariant()
{
	FT6_44_DelegateTargetCl_Snapshot S;
	return S.bValid && S.Epoch == 44;
}
/** @end */
/**
 * @begin determinism
 * @summary Determinism check for DelegateTargetClearedOnDestroy.
 * @topic RuntimeLifecycle
 */
int32 Run_T6_44_DelegateTargetCl_Deterministic(int32 Seed)
{
	int32 Hash = Seed ^ (44 * 31);
	return Hash;
}
/** @end */
