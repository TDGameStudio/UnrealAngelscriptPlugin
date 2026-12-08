/**
 * @version v1
 * @summary Sweeps directional sun pitch and yaw angles against viewport luminance masks to optimize lit-to-shadow contrast ratio.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorSceneLevel
 * @topic Access:Mutate
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:FPropertyBridge
 *
 * optimize-sun-angle-for-target-shadow-ratio-loop
 */
/**
 * @begin optimize-sun-angle-for-target-shadow-ratio-loop
 * @summary Evaluates candidate sun elevation and azimuth pairs via viewport redraw and luminance readback, selecting the orientation closest to the desired 35% shadow coverage.
 * @topic CodeMode
 */
TArray<ADirectionalLight> DirLights;
GetAllActorsOfClass(DirLights);
ADirectionalLight SunActor = DirLights.Num() > 0 ? DirLights[0] : nullptr;

float64 TargetShadowFraction = 0.35;
float64 ShadowLumaThreshold = 0.14;
float64 HighlightClipThreshold = 0.97;

// Candidate sun angles (Pitch, Yaw) exploring dramatic grazing to mid-morning angles
TArray<float64> CandPitches;
TArray<float64> CandYaws;
CandPitches.Add(-14.0); CandYaws.Add(45.0);
CandPitches.Add(-22.0); CandYaws.Add(110.0);
CandPitches.Add(-28.0); CandYaws.Add(215.0);
CandPitches.Add(-36.0); CandYaws.Add(285.0);
CandPitches.Add(-18.0); CandYaws.Add(330.0);

int32 BestCandidateIdx = -1;
float64 BestScore = 999999.0;
float64 BestShadowFrac = 0.0;
FJsonArray SweepResults;

for (int32 CIdx = 0; CIdx < CandPitches.Num(); ++CIdx)
{
	if (SunActor != nullptr)
	{
		SunActor.Modify();
		SunActor.SetActorRotation(FRotator(CandPitches[CIdx], CandYaws[CIdx], 0.0));
	}

	ViewportCapture::ForceRedrawActiveViewport();

	TArray<float32> LumaSamples;
	int32 Width = 0;
	int32 Height = 0;
	bool bReadOk = ViewportCapture::ReadActiveViewportLuminance(LumaSamples, Width, Height);

	int32 ShadowPixels = 0;
	int32 ClippedPixels = 0;
	int32 Total = LumaSamples.Num();
	for (int32 PIdx = 0; PIdx < Total; ++PIdx)
	{
		float64 L = float64(LumaSamples[PIdx]);
		if (L <= ShadowLumaThreshold) ShadowPixels += 1;
		if (L >= HighlightClipThreshold) ClippedPixels += 1;
	}

	float64 ShadowFrac = Total > 0 ? (float64(ShadowPixels) / float64(Total)) : 0.0;
	float64 ClipFrac = Total > 0 ? (float64(ClippedPixels) / float64(Total)) : 0.0;

	// Penalize deviation from target shadow fraction and any blown highlights
	float64 Score = FMath::Abs(ShadowFrac - TargetShadowFraction) + (ClipFrac * 3.0);
	if (bReadOk && Score < BestScore)
	{
		BestScore = Score;
		BestCandidateIdx = CIdx;
		BestShadowFrac = ShadowFrac;
	}

	FJsonObject Entry;
	Entry.SetNumberField("pitchDeg", CandPitches[CIdx]);
	Entry.SetNumberField("yawDeg", CandYaws[CIdx]);
	Entry.SetNumberField("shadowFraction", ShadowFrac);
	Entry.SetNumberField("clippedFraction", ClipFrac);
	Entry.SetNumberField("score", Score);
	SweepResults.AddObject(Entry);
}

// Apply winning sun orientation
if (SunActor != nullptr && BestCandidateIdx >= 0)
{
	SunActor.Modify();
	SunActor.SetActorRotation(FRotator(CandPitches[BestCandidateIdx], CandYaws[BestCandidateIdx], 0.0));
	ViewportCapture::ForceRedrawActiveViewport();
}

FJsonObject Report;
Report.SetNumberField("candidatesEvaluated", CandPitches.Num());
Report.SetNumberField("targetShadowFraction", TargetShadowFraction);
Report.SetNumberField("bestCandidateIndex", BestCandidateIdx);
Report.SetNumberField("bestShadowFraction", BestShadowFrac);
if (BestCandidateIdx >= 0)
{
	Report.SetNumberField("selectedPitchDeg", CandPitches[BestCandidateIdx]);
	Report.SetNumberField("selectedYawDeg", CandYaws[BestCandidateIdx]);
}
Report.SetArrayField("sweepResults", SweepResults);

UE_LOGFMT(LogAngelscript, Log, "Sun-angle optimization selected candidate {} (shadowFrac={}, target={}).", BestCandidateIdx, BestShadowFrac, TargetShadowFraction);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
