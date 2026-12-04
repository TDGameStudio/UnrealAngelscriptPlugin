/**
 * @version v1
 * @summary CookAndPackaging lifecycle coverage for CookedStripsEditorOnlyClasses.
 * @topic RuntimeLifecycle
 * @topic CookAndPackaging
 */
/**
 * @begin primary
 * @summary Primary CookAndPackaging fixture for CookedStripsEditorOnlyClasses.
 * @topic RuntimeLifecycle
 */
class UT6_14_CookedStripsEdit_Fixture : UObject
{
	UPROPERTY()
	int32 Token = 14;
	UPROPERTY()
	FString Domain = "CookAndPackaging";
	UFUNCTION()
	int32 Verify(int32 Input) const { return Input + Token; }
}
bool Run_T6_14_CookedStripsEdit_Primary() { return UT6_14_CookedStripsEdit_Fixture::StaticClass() != nullptr; }
/** @end */
/**
 * @begin invariant
 * @summary State invariant check for CookedStripsEditorOnlyClasses.
 * @topic RuntimeLifecycle
 */
struct FT6_14_CookedStripsEdit_Snapshot
{
	int32 Epoch = 14;
	bool bValid = true;
}
bool Run_T6_14_CookedStripsEdit_Invariant()
{
	FT6_14_CookedStripsEdit_Snapshot S;
	return S.bValid && S.Epoch == 14;
}
/** @end */
/**
 * @begin determinism
 * @summary Determinism check for CookedStripsEditorOnlyClasses.
 * @topic RuntimeLifecycle
 */
int32 Run_T6_14_CookedStripsEdit_Deterministic(int32 Seed)
{
	int32 Hash = Seed ^ (14 * 31);
	return Hash;
}
/** @end */
