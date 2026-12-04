/**
 * @version v1
 * @summary Editor integration coverage for MenuExt_ContentBrowserFolder.
 * @topic EditorIntegration
 * @topic MenuExt
 */
/**
 * @begin editor-v1
 * @summary Baseline editor integration fixture for MenuExt_ContentBrowserFolder.
 * @topic EditorIntegration
 */
#if EDITOR
class UED_15_MenuExt_ContentB_EditorHost : UObject
{
	UPROPERTY()
	int32 MenuOrder = 15;
	UFUNCTION(CallInEditor)
	void ExecuteAction() { MenuOrder += 1; }
}
#endif
bool Verify_ED_15_MenuExt_ContentB() { return 15 > 0; }
/** @end */
/**
 * @begin editor-v2
 * @parent editor-v1
 * @summary Reloaded editor integration fixture for MenuExt_ContentBrowserFolder.
 * @topic EditorIntegration
 */
#if EDITOR
class UED_15_MenuExt_ContentB_EditorHost : UObject
{
	UPROPERTY()
	int32 MenuOrder = 65;
	UPROPERTY()
	FString Section = "MenuExt";
	UFUNCTION(CallInEditor)
	void ExecuteAction() { MenuOrder += 2; }
}
#endif
bool Verify_ED_15_MenuExt_ContentB() { return 65 > 0; }
/** @end */
