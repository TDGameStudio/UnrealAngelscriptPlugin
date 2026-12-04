/**
 * @version v1
 * @summary Editor integration coverage for Blueprint_ImpactReasonStructLayoutChanged.
 * @topic EditorIntegration
 * @topic Blueprint
 */
/**
 * @begin editor-v1
 * @summary Baseline editor integration fixture for Blueprint_ImpactReasonStructLayoutChanged.
 * @topic EditorIntegration
 */
#if EDITOR
class UED_10_Blueprint_Impact_EditorHost : UObject
{
	UPROPERTY()
	int32 MenuOrder = 10;
	UFUNCTION(CallInEditor)
	void ExecuteAction() { MenuOrder += 1; }
}
#endif
bool Verify_ED_10_Blueprint_Impact() { return 10 > 0; }
/** @end */
/**
 * @begin editor-v2
 * @parent editor-v1
 * @summary Reloaded editor integration fixture for Blueprint_ImpactReasonStructLayoutChanged.
 * @topic EditorIntegration
 */
#if EDITOR
class UED_10_Blueprint_Impact_EditorHost : UObject
{
	UPROPERTY()
	int32 MenuOrder = 60;
	UPROPERTY()
	FString Section = "Blueprint";
	UFUNCTION(CallInEditor)
	void ExecuteAction() { MenuOrder += 2; }
}
#endif
bool Verify_ED_10_Blueprint_Impact() { return 60 > 0; }
/** @end */
