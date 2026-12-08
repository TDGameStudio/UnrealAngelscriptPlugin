/**
 * @version v1
 * @summary Audits loaded editor DLL modules via FModuleManager for binary size, load duration, and total startup DLL memory footprint.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:RuntimeDeepDebug
 *
 * check-startup-loaded-dll-cnt-memory-footprint
 */
/**
 * @begin check-startup-loaded-dll-cnt-memory-footprint
 * @summary Collects loaded module DLL size and load time metrics from ModuleManager and flags oversized or slow-loading startup binaries.
 * @topic CodeMode
 */
TArray<FLoadedModuleMetrics> LoadedModules;
ModuleManager::GetLoadedModuleMetrics(LoadedModules);

int64 TotalDiskBytes = 0;
float32 TotalLoadTimeMs = 0.0f;
FJsonArray SlowModules;
FJsonArray LargeModules;

for (int32 i = 0; i < LoadedModules.Num(); ++i)
{
	FLoadedModuleMetrics Info = LoadedModules[i];
	TotalDiskBytes += Info.BinarySizeBytes;
	TotalLoadTimeMs += Info.LoadDurationMs;

	float32 SizeMb = float32(Info.BinarySizeBytes) / (1024.0f * 1024.0f);
	if (Info.LoadDurationMs > 50.0f)
	{
		FJsonObject Item;
		Item.SetStringField("module", Info.ModuleName);
		Item.SetNumberField("loadDurationMs", Info.LoadDurationMs);
		Item.SetNumberField("sizeMb", SizeMb);
		SlowModules.AddObject(Item);
	}
	if (SizeMb > 25.0f)
	{
		FJsonObject Item;
		Item.SetStringField("module", Info.ModuleName);
		Item.SetNumberField("sizeMb", SizeMb);
		LargeModules.AddObject(Item);
	}
}

float32 TotalSizeMb = float32(TotalDiskBytes) / (1024.0f * 1024.0f);

FJsonObject Report;
Report.SetNumberField("loadedDllCount", LoadedModules.Num());
Report.SetNumberField("totalDllSizeMb", TotalSizeMb);
Report.SetNumberField("totalLoadTimeMs", TotalLoadTimeMs);
Report.SetNumberField("slowModuleCount", SlowModules.Num());
Report.SetNumberField("largeModuleCount", LargeModules.Num());
Report.SetArrayField("slowModules", SlowModules);
Report.SetArrayField("largeModules", LargeModules);

UE_LOGFMT(LogAngelscript, Log, "Audited {} loaded DLLs: {} MB total, {} ms cumulative load time.", LoadedModules.Num(), TotalSizeMb, TotalLoadTimeMs);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
