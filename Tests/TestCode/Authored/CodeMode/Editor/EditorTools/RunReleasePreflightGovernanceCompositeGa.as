/**
 * @version v1
 * @summary Executes a composite release pre-flight governance gate combining packaging config, plugin beta status, PSO readiness, LocRes drift, and smoke tests.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:EditorWorkflow
 *
 * run-release-preflight-governance-composite-gate
 */
/**
 * @begin run-release-preflight-governance-composite-gate
 * @summary Aggregates five release governance domains into a single pass/fail pre-flight gate report for shipping sign-off.
 * @topic CodeMode
 */
bool bUseIoStore = false;
Config::GetBool("/Script/UnrealEd.ProjectPackagingSettings", "bUseIoStore", bUseIoStore, "DefaultGame.ini");

TArray<FPluginSummaryInfo> EnabledPlugins;
PluginManager::GetEnabledPlugins(EnabledPlugins);
int32 ExperimentalPluginCount = 0;
for (int32 i = 0; i < EnabledPlugins.Num(); ++i)
{
	if (EnabledPlugins[i].bIsExperimental)
	{
		ExperimentalPluginCount += 1;
	}
}

FShaderPipelineCacheStats PsoStats;
ShaderPipelineCache::GetStats(PsoStats);
bool bPsoReady = (PsoStats.NumPrecompilesRemaining == 0 && PsoStats.HitchCount == 0);

TArray<FLocCultureCompileStatus> LocStatuses;
LocalizationAudit::GetCultureCompileStatus("Game", LocStatuses);
int32 StaleLocCount = 0;
for (int32 c = 0; c < LocStatuses.Num(); ++c)
{
	if (!LocStatuses[c].bHasLocRes || LocStatuses[c].PoLastModifiedUnix > LocStatuses[c].LocResLastModifiedUnix)
	{
		StaleLocCount += 1;
	}
}

FAutomationRunSummary LastSmoke;
AutomationTest::GetLastRunSummary("Project.Smoke.", LastSmoke);
bool bSmokeGreen = (LastSmoke.ExecutedCount > 0 && LastSmoke.FailedCount == 0);

FJsonArray FailedGates;
if (!bUseIoStore)
{
	FailedGates.AddString("PackagingConfig: bUseIoStore is disabled.");
}
if (ExperimentalPluginCount > 0)
{
	FailedGates.AddString(FString::Format("PluginGovernance: {} experimental plugins enabled.", ExperimentalPluginCount));
}
if (!bPsoReady)
{
	FailedGates.AddString(FString::Format("PsoWarmup: {} remaining, {} hitches.", PsoStats.NumPrecompilesRemaining, PsoStats.HitchCount));
}
if (StaleLocCount > 0)
{
	FailedGates.AddString(FString::Format("Localization: {} cultures have missing or stale LocRes packs.", StaleLocCount));
}
if (!bSmokeGreen)
{
	FailedGates.AddString(FString::Format("AutomationSmoke: executed={}, failed={}.", LastSmoke.ExecutedCount, LastSmoke.FailedCount));
}

bool bReleaseReady = (FailedGates.Num() == 0);

FJsonObject Report;
Report.SetBoolField("releaseReady", bReleaseReady);
Report.SetBoolField("ioStoreEnabled", bUseIoStore);
Report.SetNumberField("experimentalPluginCount", ExperimentalPluginCount);
Report.SetBoolField("psoWarmupReady", bPsoReady);
Report.SetNumberField("staleLocCultureCount", StaleLocCount);
Report.SetBoolField("smokeSuiteGreen", bSmokeGreen);
Report.SetArrayField("failedGates", FailedGates);

if (!bReleaseReady)
{
	UE_LOGFMT(LogAngelscript, Warning, "Release pre-flight governance gate FAILED ({} blocking gates).", FailedGates.Num());
}
UE_LOGFMT(LogAngelscript, Log, "Completed composite release pre-flight gate: releaseReady={}, failedGates={}.", bReleaseReady, FailedGates.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
