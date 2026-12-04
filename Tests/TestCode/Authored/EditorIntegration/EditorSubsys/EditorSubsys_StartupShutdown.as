/**
 * @version v1
 * @summary Editor integration coverage for EditorSubsys_StartupShutdown.
 * @topic EditorIntegration
 * @topic EditorSubsys
 */
/**
 * @begin editor-v1
 * @summary Baseline editor integration fixture for EditorSubsys_StartupShutdown.
 * @topic EditorIntegration
 */
#if EDITOR
class UED_21_EditorSubsys_Sta_EditorHost : UObject
{
	UPROPERTY()
	int32 MenuOrder = 21;
	UFUNCTION(CallInEditor)
	void ExecuteAction() { MenuOrder += 1; }
}
#endif
bool Verify_ED_21_EditorSubsys_Sta() { return 21 > 0; }
/** @end */
/**
 * @begin editor-v2
 * @parent editor-v1
 * @summary Reloaded editor integration fixture for EditorSubsys_StartupShutdown.
 * @topic EditorIntegration
 */
#if EDITOR
class UED_21_EditorSubsys_Sta_EditorHost : UObject
{
	UPROPERTY()
	int32 MenuOrder = 71;
	UPROPERTY()
	FString Section = "EditorSubsys";
	UFUNCTION(CallInEditor)
	void ExecuteAction() { MenuOrder += 2; }
}
#endif
bool Verify_ED_21_EditorSubsys_Sta() { return 71 > 0; }
/** @end */
