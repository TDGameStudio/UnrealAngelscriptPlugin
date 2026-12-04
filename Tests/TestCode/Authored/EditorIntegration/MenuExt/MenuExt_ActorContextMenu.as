/**
 * @version v1
 * @summary Editor integration coverage for MenuExt_ActorContextMenu.
 * @topic EditorIntegration
 * @topic MenuExt
 */
/**
 * @begin editor-v1
 * @summary Baseline editor integration fixture for MenuExt_ActorContextMenu.
 * @topic EditorIntegration
 */
#if EDITOR
class UED_14_MenuExt_ActorCon_EditorHost : UObject
{
	UPROPERTY()
	int32 MenuOrder = 14;
	UFUNCTION(CallInEditor)
	void ExecuteAction() { MenuOrder += 1; }
}
#endif
bool Verify_ED_14_MenuExt_ActorCon() { return 14 > 0; }
/** @end */
/**
 * @begin editor-v2
 * @parent editor-v1
 * @summary Reloaded editor integration fixture for MenuExt_ActorContextMenu.
 * @topic EditorIntegration
 */
#if EDITOR
class UED_14_MenuExt_ActorCon_EditorHost : UObject
{
	UPROPERTY()
	int32 MenuOrder = 64;
	UPROPERTY()
	FString Section = "MenuExt";
	UFUNCTION(CallInEditor)
	void ExecuteAction() { MenuOrder += 2; }
}
#endif
bool Verify_ED_14_MenuExt_ActorCon() { return 64 > 0; }
/** @end */
