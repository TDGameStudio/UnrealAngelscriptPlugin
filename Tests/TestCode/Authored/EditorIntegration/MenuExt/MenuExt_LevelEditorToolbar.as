/**
 * @version v1
 * @summary Editor integration coverage for MenuExt_LevelEditorToolbar.
 * @topic EditorIntegration
 * @topic MenuExt
 */
/**
 * @begin editor-v1
 * @summary Baseline editor integration fixture for MenuExt_LevelEditorToolbar.
 * @topic EditorIntegration
 */
#if EDITOR
class UED_12_MenuExt_LevelEdi_EditorHost : UObject
{
	UPROPERTY()
	int32 MenuOrder = 12;
	UFUNCTION(CallInEditor)
	void ExecuteAction() { MenuOrder += 1; }
}
#endif
bool Verify_ED_12_MenuExt_LevelEdi() { return 12 > 0; }
/** @end */
/**
 * @begin editor-v2
 * @parent editor-v1
 * @summary Reloaded editor integration fixture for MenuExt_LevelEditorToolbar.
 * @topic EditorIntegration
 */
#if EDITOR
class UED_12_MenuExt_LevelEdi_EditorHost : UObject
{
	UPROPERTY()
	int32 MenuOrder = 62;
	UPROPERTY()
	FString Section = "MenuExt";
	UFUNCTION(CallInEditor)
	void ExecuteAction() { MenuOrder += 2; }
}
#endif
bool Verify_ED_12_MenuExt_LevelEdi() { return 62 > 0; }
/** @end */
