/**
 * @version v1
 * @summary Editor integration coverage for Blueprint_ImpactReasonSignatureChanged.
 * @topic EditorIntegration
 * @topic Blueprint
 */
/**
 * @begin editor-v1
 * @summary Baseline editor integration fixture for Blueprint_ImpactReasonSignatureChanged.
 * @topic EditorIntegration
 */
#if EDITOR
class UED_5_Blueprint_Impact_EditorHost : UObject
{
	UPROPERTY()
	int32 MenuOrder = 5;
	UFUNCTION(CallInEditor)
	void ExecuteAction() { MenuOrder += 1; }
}
#endif
bool Verify_ED_5_Blueprint_Impact() { return 5 > 0; }
/** @end */
/**
 * @begin editor-v2
 * @parent editor-v1
 * @summary Reloaded editor integration fixture for Blueprint_ImpactReasonSignatureChanged.
 * @topic EditorIntegration
 */
#if EDITOR
class UED_5_Blueprint_Impact_EditorHost : UObject
{
	UPROPERTY()
	int32 MenuOrder = 55;
	UPROPERTY()
	FString Section = "Blueprint";
	UFUNCTION(CallInEditor)
	void ExecuteAction() { MenuOrder += 2; }
}
#endif
bool Verify_ED_5_Blueprint_Impact() { return 55 > 0; }
/** @end */
