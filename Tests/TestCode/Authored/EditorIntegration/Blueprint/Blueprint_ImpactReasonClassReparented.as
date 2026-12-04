/**
 * @version v1
 * @summary Editor integration coverage for Blueprint_ImpactReasonClassReparented.
 * @topic EditorIntegration
 * @topic Blueprint
 */
/**
 * @begin editor-v1
 * @summary Baseline editor integration fixture for Blueprint_ImpactReasonClassReparented.
 * @topic EditorIntegration
 */
#if EDITOR
class UED_8_Blueprint_Impact_EditorHost : UObject
{
	UPROPERTY()
	int32 MenuOrder = 8;
	UFUNCTION(CallInEditor)
	void ExecuteAction() { MenuOrder += 1; }
}
#endif
bool Verify_ED_8_Blueprint_Impact() { return 8 > 0; }
/** @end */
/**
 * @begin editor-v2
 * @parent editor-v1
 * @summary Reloaded editor integration fixture for Blueprint_ImpactReasonClassReparented.
 * @topic EditorIntegration
 */
#if EDITOR
class UED_8_Blueprint_Impact_EditorHost : UObject
{
	UPROPERTY()
	int32 MenuOrder = 58;
	UPROPERTY()
	FString Section = "Blueprint";
	UFUNCTION(CallInEditor)
	void ExecuteAction() { MenuOrder += 2; }
}
#endif
bool Verify_ED_8_Blueprint_Impact() { return 58 > 0; }
/** @end */
