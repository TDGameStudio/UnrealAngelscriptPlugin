/**
 * @version v1
 * @summary Captures the active editor viewport buffer and computes luminance histogram percentiles and clipping metrics for AI lighting critique.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:EditorWorkflow
 *
 * capture-viewport-exposure-histogram
 */
/**
 * @begin capture-viewport-exposure-histogram
 * @summary Reads pixels from the active FViewport via ClangAutoBind, builds a 16-bin luma histogram, and reports p5/p50/p95 luminance plus shadow/highlight clipping ratios.
 * @topic CodeMode
 */
FString CapturePath = FPaths::ProjectSavedDir() + "AgentTemp/ViewportAudit/LatestExposureCapture.png";
bool bCaptured = ViewportCapture::CaptureActiveViewportToFile(CapturePath, 1280, 720);

TArray<float32> LumaSamples;
int32 PixelWidth = 0;
int32 PixelHeight = 0;
bool bReadOk = ViewportCapture::ReadActiveViewportLuminance(LumaSamples, PixelWidth, PixelHeight);

int32 BinCount = 16;
TArray<int32> Histogram;
for (int32 B = 0; B < BinCount; ++B)
{
	Histogram.Add(0);
}

int32 ClippedWhiteCount = 0;
int32 CrushedBlackCount = 0;
float64 LumaSum = 0.0;
int32 SampleCount = LumaSamples.Num();

for (int32 Idx = 0; Idx < SampleCount; ++Idx)
{
	float64 Luma = FMath::Clamp(float64(LumaSamples[Idx]), 0.0, 1.0);
	LumaSum += Luma;

	if (Luma >= 0.98)
	{
		ClippedWhiteCount += 1;
	}
	else if (Luma <= 0.02)
	{
		CrushedBlackCount += 1;
	}

	int32 BinIdx = FMath::Clamp(int32(FMath::Floor(Luma * float64(BinCount))), 0, BinCount - 1);
	Histogram[BinIdx] = Histogram[BinIdx] + 1;
}

float64 MeanLuma = SampleCount > 0 ? (LumaSum / float64(SampleCount)) : 0.0;
float64 ClippedWhiteRatio = SampleCount > 0 ? (float64(ClippedWhiteCount) / float64(SampleCount)) : 0.0;
float64 CrushedBlackRatio = SampleCount > 0 ? (float64(CrushedBlackCount) / float64(SampleCount)) : 0.0;

// Estimate p5, p50 (median), and p95 from cumulative histogram counts
float64 P5Luma = 0.0;
float64 P50Luma = 0.0;
float64 P95Luma = 0.0;
int32 Running = 0;
bool bFoundP5 = false;
bool bFoundP50 = false;
bool bFoundP95 = false;

FJsonArray HistogramJson;
for (int32 B = 0; B < BinCount; ++B)
{
	HistogramJson.AddNumber(Histogram[B]);
	Running += Histogram[B];
	float64 CumFrac = SampleCount > 0 ? (float64(Running) / float64(SampleCount)) : 0.0;
	float64 BinMidLuma = (float64(B) + 0.5) / float64(BinCount);

	if (!bFoundP5 && CumFrac >= 0.05) { P5Luma = BinMidLuma; bFoundP5 = true; }
	if (!bFoundP50 && CumFrac >= 0.50) { P50Luma = BinMidLuma; bFoundP50 = true; }
	if (!bFoundP95 && CumFrac >= 0.95) { P95Luma = BinMidLuma; bFoundP95 = true; }
}

FString ExposureVerdict = "Balanced";
if (ClippedWhiteRatio > 0.06 || MeanLuma > 0.68)
{
	ExposureVerdict = "Overexposed";
}
else if (CrushedBlackRatio > 0.25 || MeanLuma < 0.16)
{
	ExposureVerdict = "Underexposed";
}

FJsonObject Report;
Report.SetBoolField("screenshotSaved", bCaptured);
Report.SetStringField("capturePath", CapturePath);
Report.SetBoolField("pixelReadOk", bReadOk);
Report.SetNumberField("width", PixelWidth);
Report.SetNumberField("height", PixelHeight);
Report.SetNumberField("meanLuminance", MeanLuma);
Report.SetNumberField("p5Luminance", P5Luma);
Report.SetNumberField("p50Luminance", P50Luma);
Report.SetNumberField("p95Luminance", P95Luma);
Report.SetNumberField("clippedWhiteRatio", ClippedWhiteRatio);
Report.SetNumberField("crushedBlackRatio", CrushedBlackRatio);
Report.SetStringField("exposureVerdict", ExposureVerdict);
Report.SetArrayField("histogram16", HistogramJson);

UE_LOGFMT(LogAngelscript, Log, "Viewport exposure audit ({}): mean={}, p50={}, clippedWhite={}, crushedBlack={}.", ExposureVerdict, MeanLuma, P50Luma, ClippedWhiteRatio, CrushedBlackRatio);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
