/**
 * @version v1
 * @summary Editor integration coverage for MenuExt_PromptMultiFieldInput.
 * @topic EditorIntegration
 * @topic MenuExt
 */
/**
 * @begin editor-v1
 * @summary Baseline editor integration fixture for MenuExt_PromptMultiFieldInput.
 * @topic EditorIntegration
 */
#if EDITOR
class UED_20_MenuExt_PromptMu_EditorHost : UObject
{
	UPROPERTY()
	int32 MenuOrder = 20;
	UFUNCTION(CallInEditor)
	void ExecuteAction() { MenuOrder += 1; }
}
#endif
bool Verify_ED_20_MenuExt_PromptMu() { return 20 > 0; }
/** @end */
/**
 * @begin editor-v2
 * @parent editor-v1
 * @summary Reloaded editor integration fixture for MenuExt_PromptMultiFieldInput.
 * @topic EditorIntegration
 */
#if EDITOR
class UED_20_MenuExt_PromptMu_EditorHost : UObject
{
	UPROPERTY()
	int32 MenuOrder = 70;
	UPROPERTY()
	FString Section = "MenuExt";
	UFUNCTION(CallInEditor)
	void ExecuteAction() { MenuOrder += 2; }
}
#endif
bool Verify_ED_20_MenuExt_PromptMu() { return 70 > 0; }
/** @end */
