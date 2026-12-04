/**
 * @version v1
 * @summary Editor integration coverage for Blueprint_AnimBlueprintParent.
 * @topic EditorIntegration
 * @topic Blueprint
 */
/**
 * @begin editor-v1
 * @summary Baseline editor integration fixture for Blueprint_AnimBlueprintParent.
 * @topic EditorIntegration
 */
#if EDITOR
class UED_4_Blueprint_AnimBl_EditorHost : UObject
{
	UPROPERTY()
	int32 MenuOrder = 4;
	UFUNCTION(CallInEditor)
	void ExecuteAction() { MenuOrder += 1; }
}
#endif
bool Verify_ED_4_Blueprint_AnimBl() { return 4 > 0; }
/** @end */
/**
 * @begin editor-v2
 * @parent editor-v1
 * @summary Reloaded editor integration fixture for Blueprint_AnimBlueprintParent.
 * @topic EditorIntegration
 */
#if EDITOR
class UED_4_Blueprint_AnimBl_EditorHost : UObject
{
	UPROPERTY()
	int32 MenuOrder = 54;
	UPROPERTY()
	FString Section = "Blueprint";
	UFUNCTION(CallInEditor)
	void ExecuteAction() { MenuOrder += 2; }
}
#endif
bool Verify_ED_4_Blueprint_AnimBl() { return 54 > 0; }
/** @end */
