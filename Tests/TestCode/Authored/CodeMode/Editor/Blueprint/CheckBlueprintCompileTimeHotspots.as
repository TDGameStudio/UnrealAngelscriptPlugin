/**
 * @version v1
 * @summary Profiles Blueprint compilation duration across /Game/ to identify slow-compiling Blueprint hotspots.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:BPGraph
 *
 * check-blueprint-compile-time-hotspots
 */
/**
 * @begin check-blueprint-compile-time-hotspots
 * @summary Compiles project Blueprints with CPU trace scoping and reports assets exceeding the compile latency budget.
 * @topic CodeMode
 */
const float64 SlowCompileThresholdMs = 150.0;

TArray<FAssetData> Assets;
IAssetRegistry::GetAssetsByPath(n"/Game", Assets, true);

FJsonArray SlowBlueprints;
float64 TotalCompileMs = 0.0;
float64 MaxCompileMs = 0.0;
FString SlowestBlueprint;
int32 CompiledCount = 0;

for (int32 Index = 0; Index < Assets.Num(); ++Index)
{
	FAssetData Asset = Assets[Index];
	if (Asset.AssetClassPath.AssetName != n"Blueprint")
	{
		continue;
	}

	UBlueprint BP = Cast<UBlueprint>(Asset.GetAsset());
	if (BP == nullptr)
	{
		continue;
	}

	FCpuProfilerTraceScoped TraceScope("CodeMode_CompileBlueprintHotspot");
	FBlueprintCompileReport CompileReport = BlueprintAudit::CompileWithReport(BP);
	CompiledCount += 1;

	float64 DurationMs = CompileReport.CompileDurationMs;
	TotalCompileMs += DurationMs;
	if (DurationMs > MaxCompileMs)
	{
		MaxCompileMs = DurationMs;
		SlowestBlueprint = Asset.PackageName.ToString();
	}

	if (DurationMs >= SlowCompileThresholdMs)
	{
		FJsonObject Entry;
		Entry.SetStringField("blueprintPath", Asset.PackageName.ToString());
		Entry.SetNumberField("compileDurationMs", DurationMs);
		Entry.SetNumberField("errorCount", CompileReport.ErrorCount);
		Entry.SetNumberField("warningCount", CompileReport.WarningCount);
		SlowBlueprints.AddObject(Entry);
	}
}

FJsonObject Report;
Report.SetNumberField("compiledCount", CompiledCount);
Report.SetNumberField("thresholdMs", SlowCompileThresholdMs);
Report.SetNumberField("totalCompileMs", TotalCompileMs);
Report.SetNumberField("maxCompileMs", MaxCompileMs);
Report.SetStringField("slowestBlueprint", SlowestBlueprint);
Report.SetNumberField("slowBlueprintCount", SlowBlueprints.Num());
Report.SetArrayField("slowBlueprints", SlowBlueprints);

if (SlowBlueprints.Num() > 0)
{
	Warning(f"Detected {SlowBlueprints.Num()} Blueprints compiling slower than {SlowCompileThresholdMs} ms (slowest: {SlowestBlueprint} at {MaxCompileMs} ms).");
}
else
{
	Log(f"Compiled {CompiledCount} Blueprints in {TotalCompileMs} ms total; none exceeded {SlowCompileThresholdMs} ms.");
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
