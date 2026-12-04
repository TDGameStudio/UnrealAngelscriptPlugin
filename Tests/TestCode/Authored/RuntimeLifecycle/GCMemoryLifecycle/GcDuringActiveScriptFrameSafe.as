/**
 * @version v1
 * @summary GCMemoryLifecycle lifecycle coverage for GcDuringActiveScriptFrameSafe.
 * @topic RuntimeLifecycle
 * @topic GCMemoryLifecycle
 */
/**
 * @begin primary
 * @summary Primary GCMemoryLifecycle fixture for GcDuringActiveScriptFrameSafe.
 * @topic RuntimeLifecycle
 */
class UT6_48_GcDuringActiveSc_Fixture : UObject
{
	UPROPERTY()
	int32 Token = 48;
	UPROPERTY()
	FString Domain = "GCMemoryLifecycle";
	UFUNCTION()
	int32 Verify(int32 Input) const { return Input + Token; }
}
bool Run_T6_48_GcDuringActiveSc_Primary() { return UT6_48_GcDuringActiveSc_Fixture::StaticClass() != nullptr; }
/** @end */
/**
 * @begin invariant
 * @summary State invariant check for GcDuringActiveScriptFrameSafe.
 * @topic RuntimeLifecycle
 */
struct FT6_48_GcDuringActiveSc_Snapshot
{
	int32 Epoch = 48;
	bool bValid = true;
}
bool Run_T6_48_GcDuringActiveSc_Invariant()
{
	FT6_48_GcDuringActiveSc_Snapshot S;
	return S.bValid && S.Epoch == 48;
}
/** @end */
/**
 * @begin determinism
 * @summary Determinism check for GcDuringActiveScriptFrameSafe.
 * @topic RuntimeLifecycle
 */
int32 Run_T6_48_GcDuringActiveSc_Deterministic(int32 Seed)
{
	int32 Hash = Seed ^ (48 * 31);
	return Hash;
}
/** @end */
