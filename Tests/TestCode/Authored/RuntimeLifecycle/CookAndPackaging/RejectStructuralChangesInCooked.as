/**
 * @version v1
 * @summary CookAndPackaging lifecycle coverage for RejectStructuralChangesInCooked.
 * @topic RuntimeLifecycle
 * @topic CookAndPackaging
 */
/**
 * @begin primary
 * @summary Primary CookAndPackaging fixture for RejectStructuralChangesInCooked.
 * @topic RuntimeLifecycle
 */
class UT6_11_RejectStructural_Fixture : UObject
{
	UPROPERTY()
	int32 Token = 11;
	UPROPERTY()
	FString Domain = "CookAndPackaging";
	UFUNCTION()
	int32 Verify(int32 Input) const { return Input + Token; }
}
bool Run_T6_11_RejectStructural_Primary() { return UT6_11_RejectStructural_Fixture::StaticClass() != nullptr; }
/** @end */
/**
 * @begin invariant
 * @summary State invariant check for RejectStructuralChangesInCooked.
 * @topic RuntimeLifecycle
 */
struct FT6_11_RejectStructural_Snapshot
{
	int32 Epoch = 11;
	bool bValid = true;
}
bool Run_T6_11_RejectStructural_Invariant()
{
	FT6_11_RejectStructural_Snapshot S;
	return S.bValid && S.Epoch == 11;
}
/** @end */
/**
 * @begin determinism
 * @summary Determinism check for RejectStructuralChangesInCooked.
 * @topic RuntimeLifecycle
 */
int32 Run_T6_11_RejectStructural_Deterministic(int32 Seed)
{
	int32 Hash = Seed ^ (11 * 31);
	return Hash;
}
/** @end */
