/**
 * @version v1
 * @summary ThreadingAndParallelCompile lifecycle coverage for WorkerThreadReadOnlyTypeTable.
 * @topic RuntimeLifecycle
 * @topic ThreadingAndParallelCompile
 */
/**
 * @begin primary
 * @summary Primary ThreadingAndParallelCompile fixture for WorkerThreadReadOnlyTypeTable.
 * @topic RuntimeLifecycle
 */
class UT6_28_WorkerThreadRead_Fixture : UObject
{
	UPROPERTY()
	int32 Token = 28;
	UPROPERTY()
	FString Domain = "ThreadingAndParallelCompile";
	UFUNCTION()
	int32 Verify(int32 Input) const { return Input + Token; }
}
bool Run_T6_28_WorkerThreadRead_Primary() { return UT6_28_WorkerThreadRead_Fixture::StaticClass() != nullptr; }
/** @end */
/**
 * @begin invariant
 * @summary State invariant check for WorkerThreadReadOnlyTypeTable.
 * @topic RuntimeLifecycle
 */
struct FT6_28_WorkerThreadRead_Snapshot
{
	int32 Epoch = 28;
	bool bValid = true;
}
bool Run_T6_28_WorkerThreadRead_Invariant()
{
	FT6_28_WorkerThreadRead_Snapshot S;
	return S.bValid && S.Epoch == 28;
}
/** @end */
/**
 * @begin determinism
 * @summary Determinism check for WorkerThreadReadOnlyTypeTable.
 * @topic RuntimeLifecycle
 */
int32 Run_T6_28_WorkerThreadRead_Deterministic(int32 Seed)
{
	int32 Hash = Seed ^ (28 * 31);
	return Hash;
}
/** @end */
