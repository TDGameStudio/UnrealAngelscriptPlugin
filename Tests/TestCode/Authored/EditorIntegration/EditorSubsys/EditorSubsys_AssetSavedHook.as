/**
 * @version v1
 * @summary Editor integration coverage for EditorSubsys_AssetSavedHook.
 * @topic EditorIntegration
 * @topic EditorSubsys
 */
/**
 * @begin editor-v1
 * @summary Baseline editor integration fixture for EditorSubsys_AssetSavedHook.
 * @topic EditorIntegration
 */
#if EDITOR
class UED_23_EditorSubsys_Ass_EditorHost : UObject
{
	UPROPERTY()
	int32 MenuOrder = 23;
	UFUNCTION(CallInEditor)
	void ExecuteAction() { MenuOrder += 1; }
}
#endif
bool Verify_ED_23_EditorSubsys_Ass() { return 23 > 0; }
/** @end */
/**
 * @begin editor-v2
 * @parent editor-v1
 * @summary Reloaded editor integration fixture for EditorSubsys_AssetSavedHook.
 * @topic EditorIntegration
 */
#if EDITOR
class UED_23_EditorSubsys_Ass_EditorHost : UObject
{
	UPROPERTY()
	int32 MenuOrder = 73;
	UPROPERTY()
	FString Section = "EditorSubsys";
	UFUNCTION(CallInEditor)
	void ExecuteAction() { MenuOrder += 2; }
}
#endif
bool Verify_ED_23_EditorSubsys_Ass() { return 73 > 0; }
/** @end */
