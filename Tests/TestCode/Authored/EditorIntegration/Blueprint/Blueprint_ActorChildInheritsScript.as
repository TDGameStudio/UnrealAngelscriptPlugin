/**
 * @version v1
 * @summary Editor integration coverage for Blueprint_ActorChildInheritsScript.
 * @topic EditorIntegration
 * @topic Blueprint
 */
/**
 * @begin editor-v1
 * @summary Baseline editor integration fixture for Blueprint_ActorChildInheritsScript.
 * @topic EditorIntegration
 */
#if EDITOR
class UED_1_Blueprint_ActorC_EditorHost : UObject
{
	UPROPERTY()
	int32 MenuOrder = 1;
	UFUNCTION(CallInEditor)
	void ExecuteAction() { MenuOrder += 1; }
}
#endif
bool Verify_ED_1_Blueprint_ActorC() { return 1 > 0; }
/** @end */
/**
 * @begin editor-v2
 * @parent editor-v1
 * @summary Reloaded editor integration fixture for Blueprint_ActorChildInheritsScript.
 * @topic EditorIntegration
 */
#if EDITOR
class UED_1_Blueprint_ActorC_EditorHost : UObject
{
	UPROPERTY()
	int32 MenuOrder = 51;
	UPROPERTY()
	FString Section = "Blueprint";
	UFUNCTION(CallInEditor)
	void ExecuteAction() { MenuOrder += 2; }
}
#endif
bool Verify_ED_1_Blueprint_ActorC() { return 51 > 0; }
/** @end */
