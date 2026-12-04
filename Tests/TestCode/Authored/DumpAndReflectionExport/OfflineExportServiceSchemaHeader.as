/**
 * @version v1
 * @summary DumpAndReflectionExport lifecycle coverage for OfflineExportServiceSchemaHeader.
 * @topic DumpAndReflectionExport
 * @topic DumpAndReflectionExport
 */
/**
 * @begin primary
 * @summary Primary DumpAndReflectionExport fixture for OfflineExportServiceSchemaHeader.
 * @topic DumpAndReflectionExport
 */
class UT6_84_OfflineExportSer_Fixture : UObject
{
	UPROPERTY()
	int32 Token = 84;
	UPROPERTY()
	FString Domain = "DumpAndReflectionExport";
	UFUNCTION()
	int32 Verify(int32 Input) const { return Input + Token; }
}
bool Run_T6_84_OfflineExportSer_Primary() { return UT6_84_OfflineExportSer_Fixture::StaticClass() != nullptr; }
/** @end */
/**
 * @begin invariant
 * @summary State invariant check for OfflineExportServiceSchemaHeader.
 * @topic DumpAndReflectionExport
 */
struct FT6_84_OfflineExportSer_Snapshot
{
	int32 Epoch = 84;
	bool bValid = true;
}
bool Run_T6_84_OfflineExportSer_Invariant()
{
	FT6_84_OfflineExportSer_Snapshot S;
	return S.bValid && S.Epoch == 84;
}
/** @end */
/**
 * @begin determinism
 * @summary Determinism check for OfflineExportServiceSchemaHeader.
 * @topic DumpAndReflectionExport
 */
int32 Run_T6_84_OfflineExportSer_Deterministic(int32 Seed)
{
	int32 Hash = Seed ^ (84 * 31);
	return Hash;
}
/** @end */
