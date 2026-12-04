/**
 * @version v1
 * @summary CookAndPackaging lifecycle coverage for ExportCookedModuleCacheMultiModule.
 * @topic RuntimeLifecycle
 * @topic CookAndPackaging
 */
/**
 * @begin primary
 * @summary Primary CookAndPackaging fixture for ExportCookedModuleCacheMultiModule.
 * @topic RuntimeLifecycle
 */
class UT6_2_ExportCookedModu_Fixture : UObject
{
	UPROPERTY()
	int32 Token = 2;
	UPROPERTY()
	FString Domain = "CookAndPackaging";
	UFUNCTION()
	int32 Verify(int32 Input) const { return Input + Token; }
}
bool Run_T6_2_ExportCookedModu_Primary() { return UT6_2_ExportCookedModu_Fixture::StaticClass() != nullptr; }
/** @end */
/**
 * @begin invariant
 * @summary State invariant check for ExportCookedModuleCacheMultiModule.
 * @topic RuntimeLifecycle
 */
struct FT6_2_ExportCookedModu_Snapshot
{
	int32 Epoch = 2;
	bool bValid = true;
}
bool Run_T6_2_ExportCookedModu_Invariant()
{
	FT6_2_ExportCookedModu_Snapshot S;
	return S.bValid && S.Epoch == 2;
}
/** @end */
/**
 * @begin determinism
 * @summary Determinism check for ExportCookedModuleCacheMultiModule.
 * @topic RuntimeLifecycle
 */
int32 Run_T6_2_ExportCookedModu_Deterministic(int32 Seed)
{
	int32 Hash = Seed ^ (2 * 31);
	return Hash;
}
/** @end */
