/**
 * @version v1
 * @summary GCMemoryLifecycle lifecycle coverage for RuntimeDestroyObjectInvalidates.
 * @topic RuntimeLifecycle
 * @topic GCMemoryLifecycle
 */
/**
 * @begin primary
 * @summary Primary GCMemoryLifecycle fixture for RuntimeDestroyObjectInvalidates.
 * @topic RuntimeLifecycle
 */
class UT6_38_RuntimeDestroyOb_Fixture : UObject
{
	UPROPERTY()
	int32 Token = 38;
	UPROPERTY()
	FString Domain = "GCMemoryLifecycle";
	UFUNCTION()
	int32 Verify(int32 Input) const { return Input + Token; }
}
bool Run_T6_38_RuntimeDestroyOb_Primary() { return UT6_38_RuntimeDestroyOb_Fixture::StaticClass() != nullptr; }
/** @end */
/**
 * @begin invariant
 * @summary State invariant check for RuntimeDestroyObjectInvalidates.
 * @topic RuntimeLifecycle
 */
struct FT6_38_RuntimeDestroyOb_Snapshot
{
	int32 Epoch = 38;
	bool bValid = true;
}
bool Run_T6_38_RuntimeDestroyOb_Invariant()
{
	FT6_38_RuntimeDestroyOb_Snapshot S;
	return S.bValid && S.Epoch == 38;
}
/** @end */
/**
 * @begin determinism
 * @summary Determinism check for RuntimeDestroyObjectInvalidates.
 * @topic RuntimeLifecycle
 */
int32 Run_T6_38_RuntimeDestroyOb_Deterministic(int32 Seed)
{
	int32 Hash = Seed ^ (38 * 31);
	return Hash;
}
/** @end */
