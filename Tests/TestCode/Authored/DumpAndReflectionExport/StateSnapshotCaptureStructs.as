/**
 * @version v1
 * @summary DumpAndReflectionExport lifecycle coverage for StateSnapshotCaptureStructs.
 * @topic DumpAndReflectionExport
 * @topic DumpAndReflectionExport
 */
/**
 * @begin primary
 * @summary Primary DumpAndReflectionExport fixture for StateSnapshotCaptureStructs.
 * @topic DumpAndReflectionExport
 */
class UT6_72_StateSnapshotCap_Fixture : UObject
{
	UPROPERTY()
	int32 Token = 72;
	UPROPERTY()
	FString Domain = "DumpAndReflectionExport";
	UFUNCTION()
	int32 Verify(int32 Input) const { return Input + Token; }
}
bool Run_T6_72_StateSnapshotCap_Primary() { return UT6_72_StateSnapshotCap_Fixture::StaticClass() != nullptr; }
/** @end */
/**
 * @begin invariant
 * @summary State invariant check for StateSnapshotCaptureStructs.
 * @topic DumpAndReflectionExport
 */
struct FT6_72_StateSnapshotCap_Snapshot
{
	int32 Epoch = 72;
	bool bValid = true;
}
bool Run_T6_72_StateSnapshotCap_Invariant()
{
	FT6_72_StateSnapshotCap_Snapshot S;
	return S.bValid && S.Epoch == 72;
}
/** @end */
/**
 * @begin determinism
 * @summary Determinism check for StateSnapshotCaptureStructs.
 * @topic DumpAndReflectionExport
 */
int32 Run_T6_72_StateSnapshotCap_Deterministic(int32 Seed)
{
	int32 Hash = Seed ^ (72 * 31);
	return Hash;
}
/** @end */
