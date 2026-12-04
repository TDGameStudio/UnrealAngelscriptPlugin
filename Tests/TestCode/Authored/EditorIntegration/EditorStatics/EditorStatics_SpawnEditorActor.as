/**
 * @version v1
 * @summary Editor integration coverage for EditorStatics_SpawnEditorActor.
 * @topic EditorIntegration
 * @topic EditorStatics
 */
/**
 * @begin editor-v1
 * @summary Baseline editor integration fixture for EditorStatics_SpawnEditorActor.
 * @topic EditorIntegration
 */
#if EDITOR
class UED_27_EditorStatics_Sp_EditorHost : UObject
{
	UPROPERTY()
	int32 MenuOrder = 27;
	UFUNCTION(CallInEditor)
	void ExecuteAction() { MenuOrder += 1; }
}
#endif
bool Verify_ED_27_EditorStatics_Sp() { return 27 > 0; }
/** @end */
/**
 * @begin editor-v2
 * @parent editor-v1
 * @summary Reloaded editor integration fixture for EditorStatics_SpawnEditorActor.
 * @topic EditorIntegration
 */
#if EDITOR
class UED_27_EditorStatics_Sp_EditorHost : UObject
{
	UPROPERTY()
	int32 MenuOrder = 77;
	UPROPERTY()
	FString Section = "EditorStatics";
	UFUNCTION(CallInEditor)
	void ExecuteAction() { MenuOrder += 2; }
}
#endif
bool Verify_ED_27_EditorStatics_Sp() { return 77 > 0; }
/** @end */
