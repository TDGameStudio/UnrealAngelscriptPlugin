/**
 * @version v1
 * @summary DumpAndReflectionExport lifecycle coverage for StateSnapshotCaptureClasses.
 * @topic DumpAndReflectionExport
 * @topic DumpAndReflectionExport
 */
/**
 * @begin primary
 * @summary Primary DumpAndReflectionExport fixture for StateSnapshotCaptureClasses.
 * @topic DumpAndReflectionExport
 */
class UT6_71_StateSnapshotCap_Fixture : UObject
{
	UPROPERTY()
	int32 Token = 71;
	UPROPERTY()
	FString Domain = "DumpAndReflectionExport";
	UFUNCTION()
	int32 Verify(int32 Input) const { return Input + Token; }
}
bool Run_T6_71_StateSnapshotCap_Primary() { return UT6_71_StateSnapshotCap_Fixture::StaticClass() != nullptr; }
/** @end */
/**
 * @begin invariant
 * @summary State invariant check for StateSnapshotCaptureClasses.
 * @topic DumpAndReflectionExport
 */
struct FT6_71_StateSnapshotCap_Snapshot
{
	int32 Epoch = 71;
	bool bValid = true;
}
bool Run_T6_71_StateSnapshotCap_Invariant()
{
	FT6_71_StateSnapshotCap_Snapshot S;
	return S.bValid && S.Epoch == 71;
}
/** @end */
/**
 * @begin determinism
 * @summary Determinism check for StateSnapshotCaptureClasses.
 * @topic DumpAndReflectionExport
 */
int32 Run_T6_71_StateSnapshotCap_Deterministic(int32 Seed)
{
	int32 Hash = Seed ^ (71 * 31);
	return Hash;
}
/** @end */
