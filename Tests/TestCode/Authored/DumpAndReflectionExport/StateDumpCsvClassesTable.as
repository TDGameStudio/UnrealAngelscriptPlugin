/**
 * @version v1
 * @summary DumpAndReflectionExport lifecycle coverage for StateDumpCsvClassesTable.
 * @topic DumpAndReflectionExport
 * @topic DumpAndReflectionExport
 */
/**
 * @begin primary
 * @summary Primary DumpAndReflectionExport fixture for StateDumpCsvClassesTable.
 * @topic DumpAndReflectionExport
 */
class UT6_79_StateDumpCsvClas_Fixture : UObject
{
	UPROPERTY()
	int32 Token = 79;
	UPROPERTY()
	FString Domain = "DumpAndReflectionExport";
	UFUNCTION()
	int32 Verify(int32 Input) const { return Input + Token; }
}
bool Run_T6_79_StateDumpCsvClas_Primary() { return UT6_79_StateDumpCsvClas_Fixture::StaticClass() != nullptr; }
/** @end */
/**
 * @begin invariant
 * @summary State invariant check for StateDumpCsvClassesTable.
 * @topic DumpAndReflectionExport
 */
struct FT6_79_StateDumpCsvClas_Snapshot
{
	int32 Epoch = 79;
	bool bValid = true;
}
bool Run_T6_79_StateDumpCsvClas_Invariant()
{
	FT6_79_StateDumpCsvClas_Snapshot S;
	return S.bValid && S.Epoch == 79;
}
/** @end */
/**
 * @begin determinism
 * @summary Determinism check for StateDumpCsvClassesTable.
 * @topic DumpAndReflectionExport
 */
int32 Run_T6_79_StateDumpCsvClas_Deterministic(int32 Seed)
{
	int32 Hash = Seed ^ (79 * 31);
	return Hash;
}
/** @end */
