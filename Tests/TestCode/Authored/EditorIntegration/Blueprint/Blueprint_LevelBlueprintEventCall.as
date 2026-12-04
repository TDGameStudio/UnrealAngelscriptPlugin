/**
 * @version v1
 * @summary Editor integration coverage for Blueprint_LevelBlueprintEventCall.
 * @topic EditorIntegration
 * @topic Blueprint
 */
/**
 * @begin editor-v1
 * @summary Baseline editor integration fixture for Blueprint_LevelBlueprintEventCall.
 * @topic EditorIntegration
 */
#if EDITOR
class UED_2_Blueprint_LevelB_EditorHost : UObject
{
	UPROPERTY()
	int32 MenuOrder = 2;
	UFUNCTION(CallInEditor)
	void ExecuteAction() { MenuOrder += 1; }
}
#endif
bool Verify_ED_2_Blueprint_LevelB() { return 2 > 0; }
/** @end */
/**
 * @begin editor-v2
 * @parent editor-v1
 * @summary Reloaded editor integration fixture for Blueprint_LevelBlueprintEventCall.
 * @topic EditorIntegration
 */
#if EDITOR
class UED_2_Blueprint_LevelB_EditorHost : UObject
{
	UPROPERTY()
	int32 MenuOrder = 52;
	UPROPERTY()
	FString Section = "Blueprint";
	UFUNCTION(CallInEditor)
	void ExecuteAction() { MenuOrder += 2; }
}
#endif
bool Verify_ED_2_Blueprint_LevelB() { return 52 > 0; }
/** @end */
