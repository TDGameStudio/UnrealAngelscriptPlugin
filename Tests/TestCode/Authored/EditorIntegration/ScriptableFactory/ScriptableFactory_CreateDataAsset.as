/**
 * @version v1
 * @summary Editor integration coverage for ScriptableFactory_CreateDataAsset.
 * @topic EditorIntegration
 * @topic ScriptableFactory
 */
/**
 * @begin editor-v1
 * @summary Baseline editor integration fixture for ScriptableFactory_CreateDataAsset.
 * @topic EditorIntegration
 */
#if EDITOR
class UED_24_ScriptableFactor_EditorHost : UObject
{
	UPROPERTY()
	int32 MenuOrder = 24;
	UFUNCTION(CallInEditor)
	void ExecuteAction() { MenuOrder += 1; }
}
#endif
bool Verify_ED_24_ScriptableFactor() { return 24 > 0; }
/** @end */
/**
 * @begin editor-v2
 * @parent editor-v1
 * @summary Reloaded editor integration fixture for ScriptableFactory_CreateDataAsset.
 * @topic EditorIntegration
 */
#if EDITOR
class UED_24_ScriptableFactor_EditorHost : UObject
{
	UPROPERTY()
	int32 MenuOrder = 74;
	UPROPERTY()
	FString Section = "ScriptableFactory";
	UFUNCTION(CallInEditor)
	void ExecuteAction() { MenuOrder += 2; }
}
#endif
bool Verify_ED_24_ScriptableFactor() { return 74 > 0; }
/** @end */
