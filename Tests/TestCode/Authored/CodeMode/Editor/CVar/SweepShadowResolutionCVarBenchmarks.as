/**
 * @version v1
 * @summary Sweeps shadow resolution and cascade count CVars across a benchmark matrix, measures frame delta impact, and restores original values.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorSceneLevel
 * @topic Access:Mutate
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ConsoleCVar
 *
 * sweep-shadow-resolution-cvar-benchmarks
 */
/**
 * @begin sweep-shadow-resolution-cvar-benchmarks
 * @summary Evaluates r.Shadow.MaxResolution and r.Shadow.CSM.MaxCascades steps with profiler scopes and restores baseline settings afterward.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("An active world is required to run the shadow CVar sweep.");
}

FConsoleVariable ShadowResVar("r.Shadow.MaxResolution", 1024);
FConsoleVariable CascadeVar("r.Shadow.CSM.MaxCascades", 4);

int32 OriginalRes = ShadowResVar.GetInt();
int32 OriginalCascades = CascadeVar.GetInt();

TArray<int32> Resolutions;
Resolutions.Add(512);
Resolutions.Add(1024);
Resolutions.Add(2048);

TArray<int32> Cascades;
Cascades.Add(2);
Cascades.Add(4);

FJsonArray MatrixResults;
float32 BaselineDeltaMs = World.GetDeltaSeconds() * 1000.0f;

for (int32 ResIdx = 0; ResIdx < Resolutions.Num(); ++ResIdx)
{
	for (int32 CasIdx = 0; CasIdx < Cascades.Num(); ++CasIdx)
	{
		FCpuProfilerTraceScoped SweepScope(FName("CodeMode.ShadowCVarSweepStep"));
		int32 TargetRes = Resolutions[ResIdx];
		int32 TargetCas = Cascades[CasIdx];

		ShadowResVar.SetInt(TargetRes);
		CascadeVar.SetInt(TargetCas);

		float32 SampleDeltaMs = World.GetDeltaSeconds() * 1000.0f;
		float32 EstimatedTexelsMp = float32(TargetRes * TargetRes * TargetCas) / 1000000.0f;

		FJsonObject Step;
		Step.SetNumberField("maxResolution", ShadowResVar.GetInt());
		Step.SetNumberField("maxCascades", CascadeVar.GetInt());
		Step.SetNumberField("estimatedShadowMegapixels", EstimatedTexelsMp);
		Step.SetNumberField("frameDeltaMs", SampleDeltaMs);
		MatrixResults.AddObject(Step);
	}
}

ShadowResVar.SetInt(OriginalRes);
CascadeVar.SetInt(OriginalCascades);

FJsonObject Report;
Report.SetStringField("world", World.GetName().ToString());
Report.SetNumberField("baselineDeltaMs", BaselineDeltaMs);
Report.SetNumberField("restoredResolution", ShadowResVar.GetInt());
Report.SetNumberField("restoredCascades", CascadeVar.GetInt());
Report.SetArrayField("sweepSteps", MatrixResults);

UE_LOGFMT(LogAngelscript, Log, "Completed {} shadow CVar sweep steps and restored {}px / {} cascades.", MatrixResults.Num(), OriginalRes, OriginalCascades);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
