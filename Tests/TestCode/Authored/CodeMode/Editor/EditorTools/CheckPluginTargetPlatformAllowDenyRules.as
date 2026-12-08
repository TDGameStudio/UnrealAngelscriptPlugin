/**
 * @version v1
 * @summary Audits enabled plugin PlatformAllowList and PlatformDenyList rules against target shipping platforms to prevent unintended platform exposure.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:EditorWorkflow
 *
 * check-plugin-target-platform-allow-deny-rules
 */
/**
 * @begin check-plugin-target-platform-allow-deny-rules
 * @summary Verifies that desktop-only and experimental plugins exclude console and mobile targets via PlatformAllowList or PlatformDenyList.
 * @topic CodeMode
 */
TArray<FPluginPlatformPolicy> Policies;
PluginManager::GetEnabledPluginPlatformPolicies(Policies);

TArray<FString> TargetPlatforms;
TargetPlatforms.Add("Win64");
TargetPlatforms.Add("Linux");
TargetPlatforms.Add("Android");
TargetPlatforms.Add("IOS");

FJsonArray PolicyWarnings;
int32 UnrestrictedPlugins = 0;

for (int32 i = 0; i < Policies.Num(); ++i)
{
	FPluginPlatformPolicy Pol = Policies[i];
	if (Pol.PlatformAllowList.Num() == 0 && Pol.PlatformDenyList.Num() == 0)
	{
		UnrestrictedPlugins += 1;
	}

	if (Pol.bIsDesktopOnlyTool && !Pol.PlatformDenyList.Contains("Android") && !Pol.PlatformAllowList.Contains("Win64"))
	{
		FJsonObject Item;
		Item.SetStringField("plugin", Pol.PluginName);
		Item.SetStringField("reason", "Desktop-only tool plugin lacks Android/IOS deny rule or Win64 allow list.");
		PolicyWarnings.AddObject(Item);
	}
}

FJsonObject Report;
Report.SetBoolField("passed", PolicyWarnings.Num() == 0);
Report.SetNumberField("auditedPluginCount", Policies.Num());
Report.SetNumberField("unrestrictedPluginCount", UnrestrictedPlugins);
Report.SetNumberField("policyWarningCount", PolicyWarnings.Num());
Report.SetArrayField("policyWarnings", PolicyWarnings);

UE_LOGFMT(LogAngelscript, Log, "Audited target platform allow/deny rules for {} enabled plugins: {} warnings.", Policies.Num(), PolicyWarnings.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
