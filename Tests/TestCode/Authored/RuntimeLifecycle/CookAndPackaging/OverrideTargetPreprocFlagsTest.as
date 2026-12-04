/**
 * @version v1
 * @summary CookAndPackaging lifecycle coverage for OverrideTargetPreprocFlagsTest.
 * @topic RuntimeLifecycle
 * @topic CookAndPackaging
 */
/**
 * @begin primary
 * @summary Primary CookAndPackaging fixture for OverrideTargetPreprocFlagsTest.
 * @topic RuntimeLifecycle
 */
class UT6_5_OverrideTargetPr_Fixture : UObject
{
	UPROPERTY()
	int32 Token = 5;
	UPROPERTY()
	FString Domain = "CookAndPackaging";
	UFUNCTION()
	int32 Verify(int32 Input) const { return Input + Token; }
}
bool Run_T6_5_OverrideTargetPr_Primary() { return UT6_5_OverrideTargetPr_Fixture::StaticClass() != nullptr; }
/** @end */
/**
 * @begin invariant
 * @summary State invariant check for OverrideTargetPreprocFlagsTest.
 * @topic RuntimeLifecycle
 */
struct FT6_5_OverrideTargetPr_Snapshot
{
	int32 Epoch = 5;
	bool bValid = true;
}
bool Run_T6_5_OverrideTargetPr_Invariant()
{
	FT6_5_OverrideTargetPr_Snapshot S;
	return S.bValid && S.Epoch == 5;
}
/** @end */
/**
 * @begin determinism
 * @summary Determinism check for OverrideTargetPreprocFlagsTest.
 * @topic RuntimeLifecycle
 */
int32 Run_T6_5_OverrideTargetPr_Deterministic(int32 Seed)
{
	int32 Hash = Seed ^ (5 * 31);
	return Hash;
}
/** @end */
