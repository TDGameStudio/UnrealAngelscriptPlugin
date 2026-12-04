/**
 * @version v1
 * @summary Editor integration coverage for Blueprint_ImpactReasonPropertyRemoved.
 * @topic EditorIntegration
 * @topic Blueprint
 */
/**
 * @begin editor-v1
 * @summary Baseline editor integration fixture for Blueprint_ImpactReasonPropertyRemoved.
 * @topic EditorIntegration
 */
#if EDITOR
class UED_6_Blueprint_Impact_EditorHost : UObject
{
	UPROPERTY()
	int32 MenuOrder = 6;
	UFUNCTION(CallInEditor)
	void ExecuteAction() { MenuOrder += 1; }
}
#endif
bool Verify_ED_6_Blueprint_Impact() { return 6 > 0; }
/** @end */
/**
 * @begin editor-v2
 * @parent editor-v1
 * @summary Reloaded editor integration fixture for Blueprint_ImpactReasonPropertyRemoved.
 * @topic EditorIntegration
 */
#if EDITOR
class UED_6_Blueprint_Impact_EditorHost : UObject
{
	UPROPERTY()
	int32 MenuOrder = 56;
	UPROPERTY()
	FString Section = "Blueprint";
	UFUNCTION(CallInEditor)
	void ExecuteAction() { MenuOrder += 2; }
}
#endif
bool Verify_ED_6_Blueprint_Impact() { return 56 > 0; }
/** @end */
