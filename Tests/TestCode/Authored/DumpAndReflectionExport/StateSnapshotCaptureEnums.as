/**
 * @version v1
 * @summary DumpAndReflectionExport lifecycle coverage for StateSnapshotCaptureEnums.
 * @topic DumpAndReflectionExport
 * @topic DumpAndReflectionExport
 */
/**
 * @begin primary
 * @summary Primary DumpAndReflectionExport fixture for StateSnapshotCaptureEnums.
 * @topic DumpAndReflectionExport
 */
class UT6_73_StateSnapshotCap_Fixture : UObject
{
	UPROPERTY()
	int32 Token = 73;
	UPROPERTY()
	FString Domain = "DumpAndReflectionExport";
	UFUNCTION()
	int32 Verify(int32 Input) const { return Input + Token; }
}
bool Run_T6_73_StateSnapshotCap_Primary() { return UT6_73_StateSnapshotCap_Fixture::StaticClass() != nullptr; }
/** @end */
/**
 * @begin invariant
 * @summary State invariant check for StateSnapshotCaptureEnums.
 * @topic DumpAndReflectionExport
 */
struct FT6_73_StateSnapshotCap_Snapshot
{
	int32 Epoch = 73;
	bool bValid = true;
}
bool Run_T6_73_StateSnapshotCap_Invariant()
{
	FT6_73_StateSnapshotCap_Snapshot S;
	return S.bValid && S.Epoch == 73;
}
/** @end */
/**
 * @begin determinism
 * @summary Determinism check for StateSnapshotCaptureEnums.
 * @topic DumpAndReflectionExport
 */
int32 Run_T6_73_StateSnapshotCap_Deterministic(int32 Seed)
{
	int32 Hash = Seed ^ (73 * 31);
	return Hash;
}
/** @end */
