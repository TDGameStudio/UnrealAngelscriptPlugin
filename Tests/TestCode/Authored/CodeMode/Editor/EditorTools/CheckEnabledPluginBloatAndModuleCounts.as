/**
 * @version v1
 * @summary Enumerates all enabled plugins via IPluginManager to audit total plugin count, module DLL footprint, and non-essential engine plugin bloat.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:EditorWorkflow
 *
 * check-enabled-plugin-bloat-and-module-counts
 */
/**
 * @begin check-enabled-plugin-bloat-and-module-counts
 * @summary Inspects IPluginManager enabled plugins, counts runtime and editor modules per plugin, and flags heavy multi-module plugins.
 * @topic CodeMode
 */
TArray<FPluginSummaryInfo> EnabledPlugins;
PluginManager::GetEnabledPlugins(EnabledPlugins);

int32 EnginePlugins = 0;
int32 ProjectPlugins = 0;
int32 TotalModules = 0;
int32 ContentBearingPlugins = 0;
FJsonArray HeavyPlugins;

for (int32 Index = 0; Index < EnabledPlugins.Num(); ++Index)
{
	FPluginSummaryInfo Info = EnabledPlugins[Index];
	TotalModules += Info.ModuleCount;

	if (Info.bIsEnginePlugin)
	{
		EnginePlugins += 1;
	}
	else
	{
		ProjectPlugins += 1;
	}

	if (Info.bCanContainContent)
	{
		ContentBearingPlugins += 1;
	}

	if (Info.ModuleCount >= 5)
	{
		FJsonObject Item;
		Item.SetStringField("name", Info.Name);
		Item.SetNumberField("moduleCount", Info.ModuleCount);
		Item.SetBoolField("isEnginePlugin", Info.bIsEnginePlugin);
		Item.SetBoolField("canContainContent", Info.bCanContainContent);
		HeavyPlugins.AddObject(Item);
	}
}

if (EnabledPlugins.Num() > 150)
{
	UE_LOGFMT(LogAngelscript, Warning, "High enabled plugin count ({} plugins, {} modules) may slow editor startup and packaging.", EnabledPlugins.Num(), TotalModules);
}

FJsonObject Report;
Report.SetNumberField("enabledPluginCount", EnabledPlugins.Num());
Report.SetNumberField("enginePluginCount", EnginePlugins);
Report.SetNumberField("projectPluginCount", ProjectPlugins);
Report.SetNumberField("contentBearingPluginCount", ContentBearingPlugins);
Report.SetNumberField("totalModuleCount", TotalModules);
Report.SetArrayField("heavyPlugins", HeavyPlugins);

UE_LOGFMT(LogAngelscript, Log, "Audited {} enabled plugins ({} project, {} engine, {} total modules).", EnabledPlugins.Num(), ProjectPlugins, EnginePlugins, TotalModules);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
