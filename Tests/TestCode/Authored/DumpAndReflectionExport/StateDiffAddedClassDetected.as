/**
 * @version v1
 * @summary DumpAndReflectionExport lifecycle coverage for StateDiffAddedClassDetected.
 * @topic DumpAndReflectionExport
 * @topic DumpAndReflectionExport
 */
/**
 * @begin primary
 * @summary Primary DumpAndReflectionExport fixture for StateDiffAddedClassDetected.
 * @topic DumpAndReflectionExport
 */
class UT6_75_StateDiffAddedCl_Fixture : UObject
{
	UPROPERTY()
	int32 Token = 75;
	UPROPERTY()
	FString Domain = "DumpAndReflectionExport";
	UFUNCTION()
	int32 Verify(int32 Input) const { return Input + Token; }
}
bool Run_T6_75_StateDiffAddedCl_Primary() { return UT6_75_StateDiffAddedCl_Fixture::StaticClass() != nullptr; }
/** @end */
/**
 * @begin invariant
 * @summary State invariant check for StateDiffAddedClassDetected.
 * @topic DumpAndReflectionExport
 */
struct FT6_75_StateDiffAddedCl_Snapshot
{
	int32 Epoch = 75;
	bool bValid = true;
}
bool Run_T6_75_StateDiffAddedCl_Invariant()
{
	FT6_75_StateDiffAddedCl_Snapshot S;
	return S.bValid && S.Epoch == 75;
}
/** @end */
/**
 * @begin determinism
 * @summary Determinism check for StateDiffAddedClassDetected.
 * @topic DumpAndReflectionExport
 */
int32 Run_T6_75_StateDiffAddedCl_Deterministic(int32 Seed)
{
	int32 Hash = Seed ^ (75 * 31);
	return Hash;
}
/** @end */
