/**
 * @version v1
 * @summary CookAndPackaging lifecycle coverage for ExportCookedModuleCacheBasic.
 * @topic RuntimeLifecycle
 * @topic CookAndPackaging
 */
/**
 * @begin primary
 * @summary Primary CookAndPackaging fixture for ExportCookedModuleCacheBasic.
 * @topic RuntimeLifecycle
 */
class UT6_1_ExportCookedModu_Fixture : UObject
{
	UPROPERTY()
	int32 Token = 1;
	UPROPERTY()
	FString Domain = "CookAndPackaging";
	UFUNCTION()
	int32 Verify(int32 Input) const { return Input + Token; }
}
bool Run_T6_1_ExportCookedModu_Primary() { return UT6_1_ExportCookedModu_Fixture::StaticClass() != nullptr; }
/** @end */
/**
 * @begin invariant
 * @summary State invariant check for ExportCookedModuleCacheBasic.
 * @topic RuntimeLifecycle
 */
struct FT6_1_ExportCookedModu_Snapshot
{
	int32 Epoch = 1;
	bool bValid = true;
}
bool Run_T6_1_ExportCookedModu_Invariant()
{
	FT6_1_ExportCookedModu_Snapshot S;
	return S.bValid && S.Epoch == 1;
}
/** @end */
/**
 * @begin determinism
 * @summary Determinism check for ExportCookedModuleCacheBasic.
 * @topic RuntimeLifecycle
 */
int32 Run_T6_1_ExportCookedModu_Deterministic(int32 Seed)
{
	int32 Hash = Seed ^ (1 * 31);
	return Hash;
}
/** @end */
