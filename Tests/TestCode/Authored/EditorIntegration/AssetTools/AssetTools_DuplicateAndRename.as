/**
 * @version v1
 * @summary Editor integration coverage for AssetTools_DuplicateAndRename.
 * @topic EditorIntegration
 * @topic AssetTools
 */
/**
 * @begin editor-v1
 * @summary Baseline editor integration fixture for AssetTools_DuplicateAndRename.
 * @topic EditorIntegration
 */
#if EDITOR
class UED_26_AssetTools_Dupli_EditorHost : UObject
{
	UPROPERTY()
	int32 MenuOrder = 26;
	UFUNCTION(CallInEditor)
	void ExecuteAction() { MenuOrder += 1; }
}
#endif
bool Verify_ED_26_AssetTools_Dupli() { return 26 > 0; }
/** @end */
/**
 * @begin editor-v2
 * @parent editor-v1
 * @summary Reloaded editor integration fixture for AssetTools_DuplicateAndRename.
 * @topic EditorIntegration
 */
#if EDITOR
class UED_26_AssetTools_Dupli_EditorHost : UObject
{
	UPROPERTY()
	int32 MenuOrder = 76;
	UPROPERTY()
	FString Section = "AssetTools";
	UFUNCTION(CallInEditor)
	void ExecuteAction() { MenuOrder += 2; }
}
#endif
bool Verify_ED_26_AssetTools_Dupli() { return 76 > 0; }
/** @end */
