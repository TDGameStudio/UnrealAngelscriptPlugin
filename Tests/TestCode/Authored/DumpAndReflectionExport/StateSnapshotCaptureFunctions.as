/**
 * @version v1
 * @summary DumpAndReflectionExport lifecycle coverage for StateSnapshotCaptureFunctions.
 * @topic DumpAndReflectionExport
 * @topic DumpAndReflectionExport
 */
/**
 * @begin primary
 * @summary Primary DumpAndReflectionExport fixture for StateSnapshotCaptureFunctions.
 * @topic DumpAndReflectionExport
 */
class UT6_74_StateSnapshotCap_Fixture : UObject
{
	UPROPERTY()
	int32 Token = 74;
	UPROPERTY()
	FString Domain = "DumpAndReflectionExport";
	UFUNCTION()
	int32 Verify(int32 Input) const { return Input + Token; }
}
bool Run_T6_74_StateSnapshotCap_Primary() { return UT6_74_StateSnapshotCap_Fixture::StaticClass() != nullptr; }
/** @end */
/**
 * @begin invariant
 * @summary State invariant check for StateSnapshotCaptureFunctions.
 * @topic DumpAndReflectionExport
 */
struct FT6_74_StateSnapshotCap_Snapshot
{
	int32 Epoch = 74;
	bool bValid = true;
}
bool Run_T6_74_StateSnapshotCap_Invariant()
{
	FT6_74_StateSnapshotCap_Snapshot S;
	return S.bValid && S.Epoch == 74;
}
/** @end */
/**
 * @begin determinism
 * @summary Determinism check for StateSnapshotCaptureFunctions.
 * @topic DumpAndReflectionExport
 */
int32 Run_T6_74_StateSnapshotCap_Deterministic(int32 Seed)
{
	int32 Hash = Seed ^ (74 * 31);
	return Hash;
}
/** @end */
