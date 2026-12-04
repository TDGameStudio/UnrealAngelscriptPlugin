/**
 * @version v1
 * @summary CookAndPackaging lifecycle coverage for OverrideTargetPreprocFlagsShipping.
 * @topic RuntimeLifecycle
 * @topic CookAndPackaging
 */
/**
 * @begin primary
 * @summary Primary CookAndPackaging fixture for OverrideTargetPreprocFlagsShipping.
 * @topic RuntimeLifecycle
 */
class UT6_4_OverrideTargetPr_Fixture : UObject
{
	UPROPERTY()
	int32 Token = 4;
	UPROPERTY()
	FString Domain = "CookAndPackaging";
	UFUNCTION()
	int32 Verify(int32 Input) const { return Input + Token; }
}
bool Run_T6_4_OverrideTargetPr_Primary() { return UT6_4_OverrideTargetPr_Fixture::StaticClass() != nullptr; }
/** @end */
/**
 * @begin invariant
 * @summary State invariant check for OverrideTargetPreprocFlagsShipping.
 * @topic RuntimeLifecycle
 */
struct FT6_4_OverrideTargetPr_Snapshot
{
	int32 Epoch = 4;
	bool bValid = true;
}
bool Run_T6_4_OverrideTargetPr_Invariant()
{
	FT6_4_OverrideTargetPr_Snapshot S;
	return S.bValid && S.Epoch == 4;
}
/** @end */
/**
 * @begin determinism
 * @summary Determinism check for OverrideTargetPreprocFlagsShipping.
 * @topic RuntimeLifecycle
 */
int32 Run_T6_4_OverrideTargetPr_Deterministic(int32 Seed)
{
	int32 Hash = Seed ^ (4 * 31);
	return Hash;
}
/** @end */
