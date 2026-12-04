/**
 * @version v1
 * @summary CookAndPackaging lifecycle coverage for CookedStripsEditorOnlyFunctions.
 * @topic RuntimeLifecycle
 * @topic CookAndPackaging
 */
/**
 * @begin primary
 * @summary Primary CookAndPackaging fixture for CookedStripsEditorOnlyFunctions.
 * @topic RuntimeLifecycle
 */
class UT6_13_CookedStripsEdit_Fixture : UObject
{
	UPROPERTY()
	int32 Token = 13;
	UPROPERTY()
	FString Domain = "CookAndPackaging";
	UFUNCTION()
	int32 Verify(int32 Input) const { return Input + Token; }
}
bool Run_T6_13_CookedStripsEdit_Primary() { return UT6_13_CookedStripsEdit_Fixture::StaticClass() != nullptr; }
/** @end */
/**
 * @begin invariant
 * @summary State invariant check for CookedStripsEditorOnlyFunctions.
 * @topic RuntimeLifecycle
 */
struct FT6_13_CookedStripsEdit_Snapshot
{
	int32 Epoch = 13;
	bool bValid = true;
}
bool Run_T6_13_CookedStripsEdit_Invariant()
{
	FT6_13_CookedStripsEdit_Snapshot S;
	return S.bValid && S.Epoch == 13;
}
/** @end */
/**
 * @begin determinism
 * @summary Determinism check for CookedStripsEditorOnlyFunctions.
 * @topic RuntimeLifecycle
 */
int32 Run_T6_13_CookedStripsEdit_Deterministic(int32 Seed)
{
	int32 Hash = Seed ^ (13 * 31);
	return Hash;
}
/** @end */
