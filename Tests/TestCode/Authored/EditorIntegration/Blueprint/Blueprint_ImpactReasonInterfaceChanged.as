/**
 * @version v1
 * @summary Editor integration coverage for Blueprint_ImpactReasonInterfaceChanged.
 * @topic EditorIntegration
 * @topic Blueprint
 */
/**
 * @begin editor-v1
 * @summary Baseline editor integration fixture for Blueprint_ImpactReasonInterfaceChanged.
 * @topic EditorIntegration
 */
#if EDITOR
class UED_9_Blueprint_Impact_EditorHost : UObject
{
	UPROPERTY()
	int32 MenuOrder = 9;
	UFUNCTION(CallInEditor)
	void ExecuteAction() { MenuOrder += 1; }
}
#endif
bool Verify_ED_9_Blueprint_Impact() { return 9 > 0; }
/** @end */
/**
 * @begin editor-v2
 * @parent editor-v1
 * @summary Reloaded editor integration fixture for Blueprint_ImpactReasonInterfaceChanged.
 * @topic EditorIntegration
 */
#if EDITOR
class UED_9_Blueprint_Impact_EditorHost : UObject
{
	UPROPERTY()
	int32 MenuOrder = 59;
	UPROPERTY()
	FString Section = "Blueprint";
	UFUNCTION(CallInEditor)
	void ExecuteAction() { MenuOrder += 2; }
}
#endif
bool Verify_ED_9_Blueprint_Impact() { return 59 > 0; }
/** @end */
