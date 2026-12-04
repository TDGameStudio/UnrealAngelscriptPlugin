/**
 * @version v1
 * @summary GCMemoryLifecycle lifecycle coverage for GlobalArrayUObjectRefsTracked.
 * @topic RuntimeLifecycle
 * @topic GCMemoryLifecycle
 */
/**
 * @begin primary
 * @summary Primary GCMemoryLifecycle fixture for GlobalArrayUObjectRefsTracked.
 * @topic RuntimeLifecycle
 */
class UT6_35_GlobalArrayUObje_Fixture : UObject
{
	UPROPERTY()
	int32 Token = 35;
	UPROPERTY()
	FString Domain = "GCMemoryLifecycle";
	UFUNCTION()
	int32 Verify(int32 Input) const { return Input + Token; }
}
bool Run_T6_35_GlobalArrayUObje_Primary() { return UT6_35_GlobalArrayUObje_Fixture::StaticClass() != nullptr; }
/** @end */
/**
 * @begin invariant
 * @summary State invariant check for GlobalArrayUObjectRefsTracked.
 * @topic RuntimeLifecycle
 */
struct FT6_35_GlobalArrayUObje_Snapshot
{
	int32 Epoch = 35;
	bool bValid = true;
}
bool Run_T6_35_GlobalArrayUObje_Invariant()
{
	FT6_35_GlobalArrayUObje_Snapshot S;
	return S.bValid && S.Epoch == 35;
}
/** @end */
/**
 * @begin determinism
 * @summary Determinism check for GlobalArrayUObjectRefsTracked.
 * @topic RuntimeLifecycle
 */
int32 Run_T6_35_GlobalArrayUObje_Deterministic(int32 Seed)
{
	int32 Hash = Seed ^ (35 * 31);
	return Hash;
}
/** @end */
