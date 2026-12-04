/**
 * @version v1
 * @summary CookAndPackaging lifecycle coverage for OverrideTargetPreprocEditorFalse.
 * @topic RuntimeLifecycle
 * @topic CookAndPackaging
 */
/**
 * @begin primary
 * @summary Primary CookAndPackaging fixture for OverrideTargetPreprocEditorFalse.
 * @topic RuntimeLifecycle
 */
class UT6_6_OverrideTargetPr_Fixture : UObject
{
	UPROPERTY()
	int32 Token = 6;
	UPROPERTY()
	FString Domain = "CookAndPackaging";
	UFUNCTION()
	int32 Verify(int32 Input) const { return Input + Token; }
}
bool Run_T6_6_OverrideTargetPr_Primary() { return UT6_6_OverrideTargetPr_Fixture::StaticClass() != nullptr; }
/** @end */
/**
 * @begin invariant
 * @summary State invariant check for OverrideTargetPreprocEditorFalse.
 * @topic RuntimeLifecycle
 */
struct FT6_6_OverrideTargetPr_Snapshot
{
	int32 Epoch = 6;
	bool bValid = true;
}
bool Run_T6_6_OverrideTargetPr_Invariant()
{
	FT6_6_OverrideTargetPr_Snapshot S;
	return S.bValid && S.Epoch == 6;
}
/** @end */
/**
 * @begin determinism
 * @summary Determinism check for OverrideTargetPreprocEditorFalse.
 * @topic RuntimeLifecycle
 */
int32 Run_T6_6_OverrideTargetPr_Deterministic(int32 Seed)
{
	int32 Hash = Seed ^ (6 * 31);
	return Hash;
}
/** @end */
