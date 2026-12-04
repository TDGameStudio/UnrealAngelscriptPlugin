/**
 * @version v1
 * @summary Editor integration coverage for EditorStatics_TransactionUndoRedo.
 * @topic EditorIntegration
 * @topic EditorStatics
 */
/**
 * @begin editor-v1
 * @summary Baseline editor integration fixture for EditorStatics_TransactionUndoRedo.
 * @topic EditorIntegration
 */
#if EDITOR
class UED_28_EditorStatics_Tr_EditorHost : UObject
{
	UPROPERTY()
	int32 MenuOrder = 28;
	UFUNCTION(CallInEditor)
	void ExecuteAction() { MenuOrder += 1; }
}
#endif
bool Verify_ED_28_EditorStatics_Tr() { return 28 > 0; }
/** @end */
/**
 * @begin editor-v2
 * @parent editor-v1
 * @summary Reloaded editor integration fixture for EditorStatics_TransactionUndoRedo.
 * @topic EditorIntegration
 */
#if EDITOR
class UED_28_EditorStatics_Tr_EditorHost : UObject
{
	UPROPERTY()
	int32 MenuOrder = 78;
	UPROPERTY()
	FString Section = "EditorStatics";
	UFUNCTION(CallInEditor)
	void ExecuteAction() { MenuOrder += 2; }
}
#endif
bool Verify_ED_28_EditorStatics_Tr() { return 78 > 0; }
/** @end */
