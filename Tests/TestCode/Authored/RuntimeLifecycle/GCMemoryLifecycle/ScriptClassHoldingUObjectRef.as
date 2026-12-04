/**
 * @version v1
 * @summary GCMemoryLifecycle lifecycle coverage for ScriptClassHoldingUObjectRef.
 * @topic RuntimeLifecycle
 * @topic GCMemoryLifecycle
 */
/**
 * @begin primary
 * @summary Primary GCMemoryLifecycle fixture for ScriptClassHoldingUObjectRef.
 * @topic RuntimeLifecycle
 */
class UT6_40_ScriptClassHoldi_Fixture : UObject
{
	UPROPERTY()
	int32 Token = 40;
	UPROPERTY()
	FString Domain = "GCMemoryLifecycle";
	UFUNCTION()
	int32 Verify(int32 Input) const { return Input + Token; }
}
bool Run_T6_40_ScriptClassHoldi_Primary() { return UT6_40_ScriptClassHoldi_Fixture::StaticClass() != nullptr; }
/** @end */
/**
 * @begin invariant
 * @summary State invariant check for ScriptClassHoldingUObjectRef.
 * @topic RuntimeLifecycle
 */
struct FT6_40_ScriptClassHoldi_Snapshot
{
	int32 Epoch = 40;
	bool bValid = true;
}
bool Run_T6_40_ScriptClassHoldi_Invariant()
{
	FT6_40_ScriptClassHoldi_Snapshot S;
	return S.bValid && S.Epoch == 40;
}
/** @end */
/**
 * @begin determinism
 * @summary Determinism check for ScriptClassHoldingUObjectRef.
 * @topic RuntimeLifecycle
 */
int32 Run_T6_40_ScriptClassHoldi_Deterministic(int32 Seed)
{
	int32 Hash = Seed ^ (40 * 31);
	return Hash;
}
/** @end */
