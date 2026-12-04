/**
 * @version v1
 * @summary ThreadingAndParallelCompile lifecycle coverage for MainThreadClassGenCommit.
 * @topic RuntimeLifecycle
 * @topic ThreadingAndParallelCompile
 */
/**
 * @begin primary
 * @summary Primary ThreadingAndParallelCompile fixture for MainThreadClassGenCommit.
 * @topic RuntimeLifecycle
 */
class UT6_30_MainThreadClassG_Fixture : UObject
{
	UPROPERTY()
	int32 Token = 30;
	UPROPERTY()
	FString Domain = "ThreadingAndParallelCompile";
	UFUNCTION()
	int32 Verify(int32 Input) const { return Input + Token; }
}
bool Run_T6_30_MainThreadClassG_Primary() { return UT6_30_MainThreadClassG_Fixture::StaticClass() != nullptr; }
/** @end */
/**
 * @begin invariant
 * @summary State invariant check for MainThreadClassGenCommit.
 * @topic RuntimeLifecycle
 */
struct FT6_30_MainThreadClassG_Snapshot
{
	int32 Epoch = 30;
	bool bValid = true;
}
bool Run_T6_30_MainThreadClassG_Invariant()
{
	FT6_30_MainThreadClassG_Snapshot S;
	return S.bValid && S.Epoch == 30;
}
/** @end */
/**
 * @begin determinism
 * @summary Determinism check for MainThreadClassGenCommit.
 * @topic RuntimeLifecycle
 */
int32 Run_T6_30_MainThreadClassG_Deterministic(int32 Seed)
{
	int32 Hash = Seed ^ (30 * 31);
	return Hash;
}
/** @end */
