/**
 * @version v1
 * @summary Editor integration coverage for EditorSubsys_SelectionChanged.
 * @topic EditorIntegration
 * @topic EditorSubsys
 */
/**
 * @begin editor-v1
 * @summary Baseline editor integration fixture for EditorSubsys_SelectionChanged.
 * @topic EditorIntegration
 */
#if EDITOR
class UED_22_EditorSubsys_Sel_EditorHost : UObject
{
	UPROPERTY()
	int32 MenuOrder = 22;
	UFUNCTION(CallInEditor)
	void ExecuteAction() { MenuOrder += 1; }
}
#endif
bool Verify_ED_22_EditorSubsys_Sel() { return 22 > 0; }
/** @end */
/**
 * @begin editor-v2
 * @parent editor-v1
 * @summary Reloaded editor integration fixture for EditorSubsys_SelectionChanged.
 * @topic EditorIntegration
 */
#if EDITOR
class UED_22_EditorSubsys_Sel_EditorHost : UObject
{
	UPROPERTY()
	int32 MenuOrder = 72;
	UPROPERTY()
	FString Section = "EditorSubsys";
	UFUNCTION(CallInEditor)
	void ExecuteAction() { MenuOrder += 2; }
}
#endif
bool Verify_ED_22_EditorSubsys_Sel() { return 72 > 0; }
/** @end */
