/**
 * @version v1
 * @summary Evaluates fast-editor-startup readiness by scoring startup map complexity, enabled plugin count, loaded DLL count, and DDC warmth.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:EditorWorkflow
 *
 * check-fast-editor-startup-readiness-checklist
 */
/**
 * @begin check-fast-editor-startup-readiness-checklist
 * @summary Aggregates startup map actor count, loaded module count, enabled plugins, and local DDC hit rate into a fast-startup readiness score.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
TArray<AActor> StartupActors;
if (World != nullptr)
{
	GetAllActorsOfClass(StartupActors);
}

TArray<FPluginSummaryInfo> EnabledPlugins;
PluginManager::GetEnabledPlugins(EnabledPlugins);

int32 LoadedModules = ModuleManager::GetLoadedModuleCount();
float32 LocalDdcHitRate = DerivedDataCache::GetLocalHitRate();

int32 Score = 100;
FJsonArray Recommendations;

if (StartupActors.Num() > 250)
{
	Score -= 25;
	Recommendations.AddString(FString::Format("Startup level has {} actors; switch EditorStartupMap to a lightweight empty or gym map.", StartupActors.Num()));
}
if (EnabledPlugins.Num() > 140)
{
	Score -= 25;
	Recommendations.AddString(FString::Format("{} plugins enabled; disable unused engine plugins in .uproject.", EnabledPlugins.Num()));
}
if (LoadedModules > 450)
{
	Score -= 25;
	Recommendations.AddString(FString::Format("{} DLL modules loaded at startup; defer optional editor tools to PostEngineInit.", LoadedModules));
}
if (LocalDdcHitRate < 0.85f)
{
	Score -= 25;
	Recommendations.AddString(FString::Format("Local DDC hit rate ({}) is below 85%; verify shared Zen/DDC endpoint.", LocalDdcHitRate));
}

FJsonObject Report;
Report.SetNumberField("readinessScore", Score);
Report.SetBoolField("passed", Score >= 75);
Report.SetNumberField("startupMapActors", StartupActors.Num());
Report.SetNumberField("enabledPluginCount", EnabledPlugins.Num());
Report.SetNumberField("loadedModuleCount", LoadedModules);
Report.SetNumberField("localDdcHitRate", LocalDdcHitRate);
Report.SetArrayField("recommendations", Recommendations);

UE_LOGFMT(LogAngelscript, Log, "Fast-editor-startup readiness score: {}/100 ({} recommendations).", Score, Recommendations.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
