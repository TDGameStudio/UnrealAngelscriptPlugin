/**
 * @version v1
 * @summary Editor integration coverage for MenuExt_LevelEditorMainMenu.
 * @topic EditorIntegration
 * @topic MenuExt
 */
/**
 * @begin editor-v1
 * @summary Baseline editor integration fixture for MenuExt_LevelEditorMainMenu.
 * @topic EditorIntegration
 */
#if EDITOR
class UED_11_MenuExt_LevelEdi_EditorHost : UObject
{
	UPROPERTY()
	int32 MenuOrder = 11;
	UFUNCTION(CallInEditor)
	void ExecuteAction() { MenuOrder += 1; }
}
#endif
bool Verify_ED_11_MenuExt_LevelEdi() { return 11 > 0; }
/** @end */
/**
 * @begin editor-v2
 * @parent editor-v1
 * @summary Reloaded editor integration fixture for MenuExt_LevelEditorMainMenu.
 * @topic EditorIntegration
 */
#if EDITOR
class UED_11_MenuExt_LevelEdi_EditorHost : UObject
{
	UPROPERTY()
	int32 MenuOrder = 61;
	UPROPERTY()
	FString Section = "MenuExt";
	UFUNCTION(CallInEditor)
	void ExecuteAction() { MenuOrder += 2; }
}
#endif
bool Verify_ED_11_MenuExt_LevelEdi() { return 61 > 0; }
/** @end */
