/**
 * @version v1
 * @summary Editor integration coverage for MenuExt_PromptModalDialog.
 * @topic EditorIntegration
 * @topic MenuExt
 */
/**
 * @begin editor-v1
 * @summary Baseline editor integration fixture for MenuExt_PromptModalDialog.
 * @topic EditorIntegration
 */
#if EDITOR
class UED_19_MenuExt_PromptMo_EditorHost : UObject
{
	UPROPERTY()
	int32 MenuOrder = 19;
	UFUNCTION(CallInEditor)
	void ExecuteAction() { MenuOrder += 1; }
}
#endif
bool Verify_ED_19_MenuExt_PromptMo() { return 19 > 0; }
/** @end */
/**
 * @begin editor-v2
 * @parent editor-v1
 * @summary Reloaded editor integration fixture for MenuExt_PromptModalDialog.
 * @topic EditorIntegration
 */
#if EDITOR
class UED_19_MenuExt_PromptMo_EditorHost : UObject
{
	UPROPERTY()
	int32 MenuOrder = 69;
	UPROPERTY()
	FString Section = "MenuExt";
	UFUNCTION(CallInEditor)
	void ExecuteAction() { MenuOrder += 2; }
}
#endif
bool Verify_ED_19_MenuExt_PromptMo() { return 69 > 0; }
/** @end */
