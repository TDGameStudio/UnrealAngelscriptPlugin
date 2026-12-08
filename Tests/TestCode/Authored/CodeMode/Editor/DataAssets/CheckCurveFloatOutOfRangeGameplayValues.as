/**
 * @version v1
 * @summary Samples UCurveFloat assets across a uniform time grid using GetFloatValue to catch negative gameplay multipliers and flat curves.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:CurveAuthoring
 *
 * check-curve-float-out-of-range-gameplay-values
 */
/**
 * @begin check-curve-float-out-of-range-gameplay-values
 * @summary Evaluates /Game/Curves/Combat UCurveFloat assets at 21 sample points to detect negative values or degenerate flat zero curves.
 * @topic CodeMode
 */
const int32 SampleCount = 21;
const float32 MinExpectedValue = 0.0f;
const float32 MaxExpectedValue = 100.0f;

TArray<FAssetData> Assets;
IAssetRegistry::GetAssetsByPath(FName("/Game/Curves/Combat"), Assets, true);

FJsonArray FlaggedCurves;
int32 ScannedCurves = 0;

for (int32 Index = 0; Index < Assets.Num(); ++Index)
{
	FAssetData Asset = Assets[Index];
	if (!Asset.IsInstanceOf(UCurveFloat::StaticClass()))
	{
		continue;
	}

	UCurveFloat Curve = Cast<UCurveFloat>(Asset.GetAsset());
	if (Curve == nullptr)
	{
		continue;
	}

	ScannedCurves += 1;
	float32 MinObserved = 1000000.0f;
	float32 MaxObserved = -1000000.0f;
	bool bHasOutOfRange = false;

	for (int32 SIdx = 0; SIdx < SampleCount; ++SIdx)
	{
		float32 SampleTime = float32(SIdx) / float32(SampleCount - 1);
		float32 SampleValue = Curve.GetFloatValue(SampleTime);
		if (SampleValue < MinObserved)
		{
			MinObserved = SampleValue;
		}
		if (SampleValue > MaxObserved)
		{
			MaxObserved = SampleValue;
		}
		if (SampleValue < MinExpectedValue || SampleValue > MaxExpectedValue)
		{
			bHasOutOfRange = true;
		}
	}

	bool bFlatZero = FMath::Abs(MinObserved) < 0.0001f && FMath::Abs(MaxObserved) < 0.0001f;
	if (bHasOutOfRange || bFlatZero)
	{
		FJsonObject Entry;
		Entry.SetStringField("curvePath", Curve.GetPathName());
		Entry.SetNumberField("minObserved", MinObserved);
		Entry.SetNumberField("maxObserved", MaxObserved);
		Entry.SetBoolField("outOfRange", bHasOutOfRange);
		Entry.SetBoolField("flatZero", bFlatZero);
		FlaggedCurves.AddObject(Entry);
	}
}

FJsonObject Report;
Report.SetNumberField("scannedCurves", ScannedCurves);
Report.SetNumberField("sampleCount", SampleCount);
Report.SetNumberField("flaggedCount", FlaggedCurves.Num());
Report.SetArrayField("flaggedCurves", FlaggedCurves);

if (FlaggedCurves.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Flagged {} combat UCurveFloat assets with out-of-range or flat-zero samples.", FlaggedCurves.Num());
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "All {} combat UCurveFloat assets sampled cleanly within [{}, {}].", ScannedCurves, MinExpectedValue, MaxExpectedValue);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
