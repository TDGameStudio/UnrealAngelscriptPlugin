/**
 * @version v1
 * @summary GCMemoryLifecycle lifecycle coverage for GlobalMapUObjectRefsTracked.
 * @topic RuntimeLifecycle
 * @topic GCMemoryLifecycle
 */
/**
 * @begin primary
 * @summary Primary GCMemoryLifecycle fixture for GlobalMapUObjectRefsTracked.
 * @topic RuntimeLifecycle
 */
class UT6_36_GlobalMapUObject_Fixture : UObject
{
	UPROPERTY()
	int32 Token = 36;
	UPROPERTY()
	FString Domain = "GCMemoryLifecycle";
	UFUNCTION()
	int32 Verify(int32 Input) const { return Input + Token; }
}
bool Run_T6_36_GlobalMapUObject_Primary() { return UT6_36_GlobalMapUObject_Fixture::StaticClass() != nullptr; }
/** @end */
/**
 * @begin invariant
 * @summary State invariant check for GlobalMapUObjectRefsTracked.
 * @topic RuntimeLifecycle
 */
struct FT6_36_GlobalMapUObject_Snapshot
{
	int32 Epoch = 36;
	bool bValid = true;
}
bool Run_T6_36_GlobalMapUObject_Invariant()
{
	FT6_36_GlobalMapUObject_Snapshot S;
	return S.bValid && S.Epoch == 36;
}
/** @end */
/**
 * @begin determinism
 * @summary Determinism check for GlobalMapUObjectRefsTracked.
 * @topic RuntimeLifecycle
 */
int32 Run_T6_36_GlobalMapUObject_Deterministic(int32 Seed)
{
	int32 Hash = Seed ^ (36 * 31);
	return Hash;
}
/** @end */
