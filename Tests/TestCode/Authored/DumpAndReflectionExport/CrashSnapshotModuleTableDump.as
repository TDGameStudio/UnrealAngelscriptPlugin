/**
 * @version v1
 * @summary DumpAndReflectionExport lifecycle coverage for CrashSnapshotModuleTableDump.
 * @topic DumpAndReflectionExport
 * @topic DumpAndReflectionExport
 */
/**
 * @begin primary
 * @summary Primary DumpAndReflectionExport fixture for CrashSnapshotModuleTableDump.
 * @topic DumpAndReflectionExport
 */
class UT6_86_CrashSnapshotMod_Fixture : UObject
{
	UPROPERTY()
	int32 Token = 86;
	UPROPERTY()
	FString Domain = "DumpAndReflectionExport";
	UFUNCTION()
	int32 Verify(int32 Input) const { return Input + Token; }
}
bool Run_T6_86_CrashSnapshotMod_Primary() { return UT6_86_CrashSnapshotMod_Fixture::StaticClass() != nullptr; }
/** @end */
/**
 * @begin invariant
 * @summary State invariant check for CrashSnapshotModuleTableDump.
 * @topic DumpAndReflectionExport
 */
struct FT6_86_CrashSnapshotMod_Snapshot
{
	int32 Epoch = 86;
	bool bValid = true;
}
bool Run_T6_86_CrashSnapshotMod_Invariant()
{
	FT6_86_CrashSnapshotMod_Snapshot S;
	return S.bValid && S.Epoch == 86;
}
/** @end */
/**
 * @begin determinism
 * @summary Determinism check for CrashSnapshotModuleTableDump.
 * @topic DumpAndReflectionExport
 */
int32 Run_T6_86_CrashSnapshotMod_Deterministic(int32 Seed)
{
	int32 Hash = Seed ^ (86 * 31);
	return Hash;
}
/** @end */
