/**
 * @version v1
 * @summary Runs a closed-loop AI exposure self-correction cycle adjusting PostProcess EV100 bias until viewport luminance converges.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorSceneLevel
 * @topic Access:Mutate
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:FPropertyBridge
 *
 * run-iterative-exposure-self-correction-loop
 */
/**
 * @begin run-iterative-exposure-self-correction-loop
 * @summary Captures viewport mean luminance across up to 6 iterations, computes proportional EV100 delta toward 0.38 mid-grey target, updates PostProcessVolume, and redraws.
 * @topic CodeMode
 */
TArray<APostProcessVolume> PPVolumes;
GetAllActorsOfClass(PPVolumes);
APostProcessVolume TargetPPV = PPVolumes.Num() > 0 ? PPVolumes[0] : nullptr;

float64 TargetMeanLuma = 0.38;
float64 ConvergenceTol = 0.035;
int32 MaxIterations = 6;
float64 CurrentEvBias = 0.0;

if (TargetPPV != nullptr)
{
	FString BiasText = CodeMode::Reflection::GetPropertyText(TargetPPV, "Settings.AutoExposureBias");
	CurrentEvBias = String::Conv_StringToDouble(BiasText);
}

bool bConverged = false;
int32 IterationsExecuted = 0;
float64 FinalMeanLuma = 0.0;
FJsonArray IterationLog;

for (int32 Iter = 0; Iter < MaxIterations; ++Iter)
{
	ViewportCapture::ForceRedrawActiveViewport();

	TArray<float32> LumaSamples;
	int32 Width = 0;
	int32 Height = 0;
	bool bReadOk = ViewportCapture::ReadActiveViewportLuminance(LumaSamples, Width, Height);
	if (!bReadOk || LumaSamples.Num() == 0)
	{
		UE_LOGFMT(LogAngelscript, Warning, "Stopping exposure loop at iteration {}: viewport luminance readback unavailable.", Iter);
		break;
	}

	float64 SumLuma = 0.0;
	for (int32 PIdx = 0; PIdx < LumaSamples.Num(); ++PIdx)
	{
		SumLuma += FMath::Clamp(float64(LumaSamples[PIdx]), 0.0, 1.0);
	}
	float64 MeanLuma = SumLuma / float64(LumaSamples.Num());
	FinalMeanLuma = MeanLuma;
	IterationsExecuted += 1;

	float64 ErrorLuma = TargetMeanLuma - MeanLuma;
	FJsonObject StepEntry;
	StepEntry.SetNumberField("iteration", Iter);
	StepEntry.SetNumberField("evBiasBefore", CurrentEvBias);
	StepEntry.SetNumberField("measuredMeanLuma", MeanLuma);
	StepEntry.SetNumberField("lumaError", ErrorLuma);

	if (FMath::Abs(ErrorLuma) <= ConvergenceTol)
	{
		bConverged = true;
		StepEntry.SetNumberField("evDeltaApplied", 0.0);
		IterationLog.AddObject(StepEntry);
		break;
	}

	// Proportional EV100 step in log2 luminance space, clamped for stability
	float64 SafeMeasured = FMath::Max(0.02, MeanLuma);
	float64 RawEvDelta = FMath::Log2(TargetMeanLuma / SafeMeasured) * 0.65;
	float64 ClampedEvDelta = FMath::Clamp(RawEvDelta, -1.25, 1.25);
	CurrentEvBias = FMath::Clamp(CurrentEvBias + ClampedEvDelta, -4.0, 4.0);

	if (TargetPPV != nullptr)
	{
		TargetPPV.Modify();
		CodeMode::Reflection::SetPropertyText(TargetPPV, "Settings.bOverride_AutoExposureBias", "True");
		CodeMode::Reflection::SetPropertyText(TargetPPV, "Settings.AutoExposureBias", FString::Format("{}", CurrentEvBias));
	}

	StepEntry.SetNumberField("evDeltaApplied", ClampedEvDelta);
	StepEntry.SetNumberField("evBiasAfter", CurrentEvBias);
	IterationLog.AddObject(StepEntry);
}

FJsonObject Report;
Report.SetBoolField("converged", bConverged);
Report.SetNumberField("iterationsExecuted", IterationsExecuted);
Report.SetNumberField("targetMeanLuma", TargetMeanLuma);
Report.SetNumberField("finalMeanLuma", FinalMeanLuma);
Report.SetNumberField("finalEvBias", CurrentEvBias);
Report.SetArrayField("history", IterationLog);

UE_LOGFMT(LogAngelscript, Log, "Exposure self-correction loop finished in {} steps (converged={}, finalLuma={}, finalEV={}).", IterationsExecuted, bConverged, FinalMeanLuma, CurrentEvBias);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
