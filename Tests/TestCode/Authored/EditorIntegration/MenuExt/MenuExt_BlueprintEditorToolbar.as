/**
 * @version v1
 * @summary Editor integration coverage for MenuExt_BlueprintEditorToolbar.
 * @topic EditorIntegration
 * @topic MenuExt
 */
/**
 * @begin editor-v1
 * @summary Baseline editor integration fixture for MenuExt_BlueprintEditorToolbar.
 * @topic EditorIntegration
 */
#if EDITOR
class UED_16_MenuExt_Blueprin_EditorHost : UObject
{
	UPROPERTY()
	int32 MenuOrder = 16;
	UFUNCTION(CallInEditor)
	void ExecuteAction() { MenuOrder += 1; }
}
#endif
bool Verify_ED_16_MenuExt_Blueprin() { return 16 > 0; }
/** @end */
/**
 * @begin editor-v2
 * @parent editor-v1
 * @summary Reloaded editor integration fixture for MenuExt_BlueprintEditorToolbar.
 * @topic EditorIntegration
 */
#if EDITOR
class UED_16_MenuExt_Blueprin_EditorHost : UObject
{
	UPROPERTY()
	int32 MenuOrder = 66;
	UPROPERTY()
	FString Section = "MenuExt";
	UFUNCTION(CallInEditor)
	void ExecuteAction() { MenuOrder += 2; }
}
#endif
bool Verify_ED_16_MenuExt_Blueprin() { return 66 > 0; }
/** @end */
