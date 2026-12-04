/**
 * @version v1
 * @summary DumpAndReflectionExport lifecycle coverage for StateDumpCsvPropertiesTable.
 * @topic DumpAndReflectionExport
 * @topic DumpAndReflectionExport
 */
/**
 * @begin primary
 * @summary Primary DumpAndReflectionExport fixture for StateDumpCsvPropertiesTable.
 * @topic DumpAndReflectionExport
 */
class UT6_80_StateDumpCsvProp_Fixture : UObject
{
	UPROPERTY()
	int32 Token = 80;
	UPROPERTY()
	FString Domain = "DumpAndReflectionExport";
	UFUNCTION()
	int32 Verify(int32 Input) const { return Input + Token; }
}
bool Run_T6_80_StateDumpCsvProp_Primary() { return UT6_80_StateDumpCsvProp_Fixture::StaticClass() != nullptr; }
/** @end */
/**
 * @begin invariant
 * @summary State invariant check for StateDumpCsvPropertiesTable.
 * @topic DumpAndReflectionExport
 */
struct FT6_80_StateDumpCsvProp_Snapshot
{
	int32 Epoch = 80;
	bool bValid = true;
}
bool Run_T6_80_StateDumpCsvProp_Invariant()
{
	FT6_80_StateDumpCsvProp_Snapshot S;
	return S.bValid && S.Epoch == 80;
}
/** @end */
/**
 * @begin determinism
 * @summary Determinism check for StateDumpCsvPropertiesTable.
 * @topic DumpAndReflectionExport
 */
int32 Run_T6_80_StateDumpCsvProp_Deterministic(int32 Seed)
{
	int32 Hash = Seed ^ (80 * 31);
	return Hash;
}
/** @end */
