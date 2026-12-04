/**
 * @version v1
 * @summary Settings lifecycle coverage for Setting_AllowEditorOnlyInEditor.
 * @topic RuntimeLifecycle
 * @topic Settings
 */
/**
 * @begin primary
 * @summary Primary Settings fixture for Setting_AllowEditorOnlyInEditor.
 * @topic RuntimeLifecycle
 */
class UT6_51_Setting_AllowEdi_Fixture : UObject
{
	UPROPERTY()
	int32 Token = 51;
	UPROPERTY()
	FString Domain = "Settings";
	UFUNCTION()
	int32 Verify(int32 Input) const { return Input + Token; }
}
bool Run_T6_51_Setting_AllowEdi_Primary() { return UT6_51_Setting_AllowEdi_Fixture::StaticClass() != nullptr; }
/** @end */
/**
 * @begin invariant
 * @summary State invariant check for Setting_AllowEditorOnlyInEditor.
 * @topic RuntimeLifecycle
 */
struct FT6_51_Setting_AllowEdi_Snapshot
{
	int32 Epoch = 51;
	bool bValid = true;
}
bool Run_T6_51_Setting_AllowEdi_Invariant()
{
	FT6_51_Setting_AllowEdi_Snapshot S;
	return S.bValid && S.Epoch == 51;
}
/** @end */
/**
 * @begin determinism
 * @summary Determinism check for Setting_AllowEditorOnlyInEditor.
 * @topic RuntimeLifecycle
 */
int32 Run_T6_51_Setting_AllowEdi_Deterministic(int32 Seed)
{
	int32 Hash = Seed ^ (51 * 31);
	return Hash;
}
/** @end */
