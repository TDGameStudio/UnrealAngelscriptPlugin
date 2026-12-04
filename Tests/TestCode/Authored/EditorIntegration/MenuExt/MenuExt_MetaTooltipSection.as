/**
 * @version v1
 * @summary Editor integration coverage for MenuExt_MetaTooltipSection.
 * @topic EditorIntegration
 * @topic MenuExt
 */
/**
 * @begin editor-v1
 * @summary Baseline editor integration fixture for MenuExt_MetaTooltipSection.
 * @topic EditorIntegration
 */
#if EDITOR
class UED_18_MenuExt_MetaTool_EditorHost : UObject
{
	UPROPERTY()
	int32 MenuOrder = 18;
	UFUNCTION(CallInEditor)
	void ExecuteAction() { MenuOrder += 1; }
}
#endif
bool Verify_ED_18_MenuExt_MetaTool() { return 18 > 0; }
/** @end */
/**
 * @begin editor-v2
 * @parent editor-v1
 * @summary Reloaded editor integration fixture for MenuExt_MetaTooltipSection.
 * @topic EditorIntegration
 */
#if EDITOR
class UED_18_MenuExt_MetaTool_EditorHost : UObject
{
	UPROPERTY()
	int32 MenuOrder = 68;
	UPROPERTY()
	FString Section = "MenuExt";
	UFUNCTION(CallInEditor)
	void ExecuteAction() { MenuOrder += 2; }
}
#endif
bool Verify_ED_18_MenuExt_MetaTool() { return 68 > 0; }
/** @end */
