/**
 * @version v1
 * @summary Editor integration coverage for Blueprint_WidgetBlueprintParent.
 * @topic EditorIntegration
 * @topic Blueprint
 */
/**
 * @begin editor-v1
 * @summary Baseline editor integration fixture for Blueprint_WidgetBlueprintParent.
 * @topic EditorIntegration
 */
#if EDITOR
class UED_3_Blueprint_Widget_EditorHost : UObject
{
	UPROPERTY()
	int32 MenuOrder = 3;
	UFUNCTION(CallInEditor)
	void ExecuteAction() { MenuOrder += 1; }
}
#endif
bool Verify_ED_3_Blueprint_Widget() { return 3 > 0; }
/** @end */
/**
 * @begin editor-v2
 * @parent editor-v1
 * @summary Reloaded editor integration fixture for Blueprint_WidgetBlueprintParent.
 * @topic EditorIntegration
 */
#if EDITOR
class UED_3_Blueprint_Widget_EditorHost : UObject
{
	UPROPERTY()
	int32 MenuOrder = 53;
	UPROPERTY()
	FString Section = "Blueprint";
	UFUNCTION(CallInEditor)
	void ExecuteAction() { MenuOrder += 2; }
}
#endif
bool Verify_ED_3_Blueprint_Widget() { return 53 > 0; }
/** @end */
