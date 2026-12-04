/**
 * @version v1
 * @summary Editor integration coverage for MenuExt_AssetContextMenu.
 * @topic EditorIntegration
 * @topic MenuExt
 */
/**
 * @begin editor-v1
 * @summary Baseline editor integration fixture for MenuExt_AssetContextMenu.
 * @topic EditorIntegration
 */
#if EDITOR
class UED_13_MenuExt_AssetCon_EditorHost : UObject
{
	UPROPERTY()
	int32 MenuOrder = 13;
	UFUNCTION(CallInEditor)
	void ExecuteAction() { MenuOrder += 1; }
}
#endif
bool Verify_ED_13_MenuExt_AssetCon() { return 13 > 0; }
/** @end */
/**
 * @begin editor-v2
 * @parent editor-v1
 * @summary Reloaded editor integration fixture for MenuExt_AssetContextMenu.
 * @topic EditorIntegration
 */
#if EDITOR
class UED_13_MenuExt_AssetCon_EditorHost : UObject
{
	UPROPERTY()
	int32 MenuOrder = 63;
	UPROPERTY()
	FString Section = "MenuExt";
	UFUNCTION(CallInEditor)
	void ExecuteAction() { MenuOrder += 2; }
}
#endif
bool Verify_ED_13_MenuExt_AssetCon() { return 63 > 0; }
/** @end */
