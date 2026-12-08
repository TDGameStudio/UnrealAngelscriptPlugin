/**
 * @version v1
 * @summary Balances studio key-to-fill contrast ratio by comparing bright-side and shadow-side viewport luminance regions iteratively.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorSceneLevel
 * @topic Access:Mutate
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:FPropertyBridge
 *
 * balance-key-fill-contrast-via-probe-capture
 */
/**
 * @begin balance-key-fill-contrast-via-probe-capture
 * @summary Reads left-half vs right-half hero viewport luminance regions and iteratively tunes StudioRig_FillLight intensity to converge on a 4:1 cinema contrast ratio.
 * @topic CodeMode
 */
TArray<ARectLight> RectLights;
GetAllActorsOfClass(RectLights);

ARectLight FillLightActor = nullptr;
for (int32 Idx = 0; Idx < RectLights.Num(); ++Idx)
{
	if (RectLights[Idx] != nullptr && RectLights[Idx].GetActorNameOrLabel().Contains("FillLight"))
	{
		FillLightActor = RectLights[Idx];
		break;
	}
}

float64 TargetContrastRatio = 4.0;
float64 RatioTolerance = 0.35;
int32 MaxSteps = 5;

float64 CurrentFillIntensity = 2000.0;
if (FillLightActor != nullptr && FillLightActor.RectLightComponent != nullptr)
{
	CurrentFillIntensity = FillLightActor.RectLightComponent.Intensity;
}

bool bBalanced = false;
float64 FinalRatio = 0.0;
int32 StepsRun = 0;
FJsonArray StepHistory;

for (int32 Step = 0; Step < MaxSteps; ++Step)
{
	ViewportCapture::ForceRedrawActiveViewport();

	TArray<float32> LumaSamples;
	int32 Width = 0;
	int32 Height = 0;
	bool bReadOk = ViewportCapture::ReadActiveViewportLuminance(LumaSamples, Width, Height);
	if (!bReadOk || Width <= 2 || Height <= 2 || LumaSamples.Num() < Width * Height)
	{
		break;
	}

	// Sample central hero crop (middle 50% vertically), split into left (shadow) and right (key) halves
	int32 YStart = Height / 4;
	int32 YEnd = (Height * 3) / 4;
	int32 XMid = Width / 2;

	float64 LeftSum = 0.0;
	int32 LeftCount = 0;
	float64 RightSum = 0.0;
	int32 RightCount = 0;

	for (int32 Y = YStart; Y < YEnd; ++Y)
	{
		for (int32 X = Width / 4; X < (Width * 3) / 4; ++X)
		{
			float64 L = float64(LumaSamples[Y * Width + X]);
			if (X < XMid)
			{
				LeftSum += L;
				LeftCount += 1;
			}
			else
			{
				RightSum += L;
				RightCount += 1;
			}
		}
	}

	float64 LeftMean = LeftCount > 0 ? (LeftSum / float64(LeftCount)) : 0.01;
	float64 RightMean = RightCount > 0 ? (RightSum / float64(RightCount)) : 0.01;
	float64 KeyLuma = FMath::Max(LeftMean, RightMean);
	float64 ShadowLuma = FMath::Max(0.01, FMath::Min(LeftMean, RightMean));
	float64 MeasuredRatio = KeyLuma / ShadowLuma;
	FinalRatio = MeasuredRatio;
	StepsRun += 1;

	FJsonObject StepObj;
	StepObj.SetNumberField("step", Step);
	StepObj.SetNumberField("fillIntensity", CurrentFillIntensity);
	StepObj.SetNumberField("measuredContrastRatio", MeasuredRatio);
	StepHistory.AddObject(StepObj);

	if (FMath::Abs(MeasuredRatio - TargetContrastRatio) <= RatioTolerance)
	{
		bBalanced = true;
		break;
	}

	// Adjust fill light intensity inversely to contrast ratio error
	float64 ScaleFactor = FMath::Clamp(MeasuredRatio / TargetContrastRatio, 0.55, 1.65);
	CurrentFillIntensity = FMath::Clamp(CurrentFillIntensity * ScaleFactor, 150.0, 25000.0);

	if (FillLightActor != nullptr && FillLightActor.RectLightComponent != nullptr)
	{
		FillLightActor.Modify();
		FillLightActor.RectLightComponent.SetIntensity(CurrentFillIntensity);
	}
}

FJsonObject Report;
Report.SetBoolField("fillLightFound", FillLightActor != nullptr);
Report.SetBoolField("balanced", bBalanced);
Report.SetNumberField("targetContrastRatio", TargetContrastRatio);
Report.SetNumberField("finalContrastRatio", FinalRatio);
Report.SetNumberField("finalFillIntensity", CurrentFillIntensity);
Report.SetNumberField("stepsRun", StepsRun);
Report.SetArrayField("history", StepHistory);

UE_LOGFMT(LogAngelscript, Log, "Key-to-fill contrast loop finished in {} steps (ratio={}:1, target={}:1, fillIntensity={}).", StepsRun, FinalRatio, TargetContrastRatio, CurrentFillIntensity);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
