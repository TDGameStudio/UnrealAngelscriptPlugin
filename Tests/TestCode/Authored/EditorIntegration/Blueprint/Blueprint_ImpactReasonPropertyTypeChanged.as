/**
 * @version v1
 * @summary Editor integration coverage for Blueprint_ImpactReasonPropertyTypeChanged.
 * @topic EditorIntegration
 * @topic Blueprint
 */
/**
 * @begin editor-v1
 * @summary Baseline editor integration fixture for Blueprint_ImpactReasonPropertyTypeChanged.
 * @topic EditorIntegration
 */
#if EDITOR
class UED_7_Blueprint_Impact_EditorHost : UObject
{
	UPROPERTY()
	int32 MenuOrder = 7;
	UFUNCTION(CallInEditor)
	void ExecuteAction() { MenuOrder += 1; }
}
#endif
bool Verify_ED_7_Blueprint_Impact() { return 7 > 0; }
/** @end */
/**
 * @begin editor-v2
 * @parent editor-v1
 * @summary Reloaded editor integration fixture for Blueprint_ImpactReasonPropertyTypeChanged.
 * @topic EditorIntegration
 */
#if EDITOR
class UED_7_Blueprint_Impact_EditorHost : UObject
{
	UPROPERTY()
	int32 MenuOrder = 57;
	UPROPERTY()
	FString Section = "Blueprint";
	UFUNCTION(CallInEditor)
	void ExecuteAction() { MenuOrder += 2; }
}
#endif
bool Verify_ED_7_Blueprint_Impact() { return 57 > 0; }
/** @end */
