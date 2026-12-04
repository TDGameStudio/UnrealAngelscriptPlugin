/**
 * @version v1
 * @summary Editor integration coverage for MenuExt_MetaDisplayNameIcon.
 * @topic EditorIntegration
 * @topic MenuExt
 */
/**
 * @begin editor-v1
 * @summary Baseline editor integration fixture for MenuExt_MetaDisplayNameIcon.
 * @topic EditorIntegration
 */
#if EDITOR
class UED_17_MenuExt_MetaDisp_EditorHost : UObject
{
	UPROPERTY()
	int32 MenuOrder = 17;
	UFUNCTION(CallInEditor)
	void ExecuteAction() { MenuOrder += 1; }
}
#endif
bool Verify_ED_17_MenuExt_MetaDisp() { return 17 > 0; }
/** @end */
/**
 * @begin editor-v2
 * @parent editor-v1
 * @summary Reloaded editor integration fixture for MenuExt_MetaDisplayNameIcon.
 * @topic EditorIntegration
 */
#if EDITOR
class UED_17_MenuExt_MetaDisp_EditorHost : UObject
{
	UPROPERTY()
	int32 MenuOrder = 67;
	UPROPERTY()
	FString Section = "MenuExt";
	UFUNCTION(CallInEditor)
	void ExecuteAction() { MenuOrder += 2; }
}
#endif
bool Verify_ED_17_MenuExt_MetaDisp() { return 67 > 0; }
/** @end */
