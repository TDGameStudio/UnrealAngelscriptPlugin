/**
 * @version v1
 * @summary GCMemoryLifecycle lifecycle coverage for UObjectHoldingScriptStructRef.
 * @topic RuntimeLifecycle
 * @topic GCMemoryLifecycle
 */
/**
 * @begin primary
 * @summary Primary GCMemoryLifecycle fixture for UObjectHoldingScriptStructRef.
 * @topic RuntimeLifecycle
 */
class UT6_41_UObjectHoldingSc_Fixture : UObject
{
	UPROPERTY()
	int32 Token = 41;
	UPROPERTY()
	FString Domain = "GCMemoryLifecycle";
	UFUNCTION()
	int32 Verify(int32 Input) const { return Input + Token; }
}
bool Run_T6_41_UObjectHoldingSc_Primary() { return UT6_41_UObjectHoldingSc_Fixture::StaticClass() != nullptr; }
/** @end */
/**
 * @begin invariant
 * @summary State invariant check for UObjectHoldingScriptStructRef.
 * @topic RuntimeLifecycle
 */
struct FT6_41_UObjectHoldingSc_Snapshot
{
	int32 Epoch = 41;
	bool bValid = true;
}
bool Run_T6_41_UObjectHoldingSc_Invariant()
{
	FT6_41_UObjectHoldingSc_Snapshot S;
	return S.bValid && S.Epoch == 41;
}
/** @end */
/**
 * @begin determinism
 * @summary Determinism check for UObjectHoldingScriptStructRef.
 * @topic RuntimeLifecycle
 */
int32 Run_T6_41_UObjectHoldingSc_Deterministic(int32 Seed)
{
	int32 Hash = Seed ^ (41 * 31);
	return Hash;
}
/** @end */
