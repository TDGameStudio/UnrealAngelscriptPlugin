/**
 * @version v1
 * @summary Editor integration coverage for ScriptableFactory_CanCreateCheck.
 * @topic EditorIntegration
 * @topic ScriptableFactory
 */
/**
 * @begin editor-v1
 * @summary Baseline editor integration fixture for ScriptableFactory_CanCreateCheck.
 * @topic EditorIntegration
 */
#if EDITOR
class UED_25_ScriptableFactor_EditorHost : UObject
{
	UPROPERTY()
	int32 MenuOrder = 25;
	UFUNCTION(CallInEditor)
	void ExecuteAction() { MenuOrder += 1; }
}
#endif
bool Verify_ED_25_ScriptableFactor() { return 25 > 0; }
/** @end */
/**
 * @begin editor-v2
 * @parent editor-v1
 * @summary Reloaded editor integration fixture for ScriptableFactory_CanCreateCheck.
 * @topic EditorIntegration
 */
#if EDITOR
class UED_25_ScriptableFactor_EditorHost : UObject
{
	UPROPERTY()
	int32 MenuOrder = 75;
	UPROPERTY()
	FString Section = "ScriptableFactory";
	UFUNCTION(CallInEditor)
	void ExecuteAction() { MenuOrder += 2; }
}
#endif
bool Verify_ED_25_ScriptableFactor() { return 75 > 0; }
/** @end */
