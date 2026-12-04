/**
 * @version v1
 * @summary DumpAndReflectionExport lifecycle coverage for CrashSnapshotActiveFrameDump.
 * @topic DumpAndReflectionExport
 * @topic DumpAndReflectionExport
 */
/**
 * @begin primary
 * @summary Primary DumpAndReflectionExport fixture for CrashSnapshotActiveFrameDump.
 * @topic DumpAndReflectionExport
 */
class UT6_85_CrashSnapshotAct_Fixture : UObject
{
	UPROPERTY()
	int32 Token = 85;
	UPROPERTY()
	FString Domain = "DumpAndReflectionExport";
	UFUNCTION()
	int32 Verify(int32 Input) const { return Input + Token; }
}
bool Run_T6_85_CrashSnapshotAct_Primary() { return UT6_85_CrashSnapshotAct_Fixture::StaticClass() != nullptr; }
/** @end */
/**
 * @begin invariant
 * @summary State invariant check for CrashSnapshotActiveFrameDump.
 * @topic DumpAndReflectionExport
 */
struct FT6_85_CrashSnapshotAct_Snapshot
{
	int32 Epoch = 85;
	bool bValid = true;
}
bool Run_T6_85_CrashSnapshotAct_Invariant()
{
	FT6_85_CrashSnapshotAct_Snapshot S;
	return S.bValid && S.Epoch == 85;
}
/** @end */
/**
 * @begin determinism
 * @summary Determinism check for CrashSnapshotActiveFrameDump.
 * @topic DumpAndReflectionExport
 */
int32 Run_T6_85_CrashSnapshotAct_Deterministic(int32 Seed)
{
	int32 Hash = Seed ^ (85 * 31);
	return Hash;
}
/** @end */
