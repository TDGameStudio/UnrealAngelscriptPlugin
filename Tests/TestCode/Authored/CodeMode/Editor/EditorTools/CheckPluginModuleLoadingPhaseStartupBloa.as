/**
 * @version v1
 * @summary Audits IPluginManager module LoadingPhase declarations to flag plugins loading in EarliestPossible or PostConfigInit that delay startup.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:EditorWorkflow
 *
 * check-plugin-module-loading-phase-startup-bloa
 */
/**
 * @begin check-plugin-module-loading-phase-startup-bloa
 * @summary Enumerates plugin module descriptors across all enabled plugins and counts early-phase modules that block editor splash initialization.
 * @topic CodeMode
 */
TArray<FPluginModuleDescriptor> Modules;
PluginManager::GetAllEnabledModuleDescriptors(Modules);

TMap<FString, int32> PhaseCounts;
FJsonArray EarlyPhaseModules;

for (int32 i = 0; i < Modules.Num(); ++i)
{
	FPluginModuleDescriptor Mod = Modules[i];
	int32 Prev = 0;
	if (PhaseCounts.Contains(Mod.LoadingPhase))
	{
		Prev = PhaseCounts[Mod.LoadingPhase];
	}
	PhaseCounts.Add(Mod.LoadingPhase, Prev + 1);

	bool bIsEarlyPhase = (Mod.LoadingPhase == "EarliestPossible" || Mod.LoadingPhase == "PostConfigInit" || Mod.LoadingPhase == "PreLoadingScreen");
	if (bIsEarlyPhase && !Mod.bIsEnginePlugin)
	{
		FJsonObject Item;
		Item.SetStringField("plugin", Mod.PluginName);
		Item.SetStringField("module", Mod.ModuleName);
		Item.SetStringField("moduleType", Mod.ModuleType);
		Item.SetStringField("loadingPhase", Mod.LoadingPhase);
		EarlyPhaseModules.AddObject(Item);
	}
}

FJsonObject PhaseHistogram;
for (auto& __Pair : PhaseCounts)
{
	auto PhaseName = __Pair.Key;
	auto Count = __Pair.Value;
	PhaseHistogram.SetNumberField(PhaseName, Count);
}

FJsonObject Report;
Report.SetBoolField("passed", EarlyPhaseModules.Num() <= 5);
Report.SetNumberField("totalModuleDescriptors", Modules.Num());
Report.SetNumberField("earlyProjectModuleCount", EarlyPhaseModules.Num());
Report.SetObjectField("loadingPhaseHistogram", PhaseHistogram);
Report.SetArrayField("earlyProjectModules", EarlyPhaseModules);

UE_LOGFMT(LogAngelscript, Log, "Audited {} plugin module LoadingPhase entries: {} early-phase project modules.", Modules.Num(), EarlyPhaseModules.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
