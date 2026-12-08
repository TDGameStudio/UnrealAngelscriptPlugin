/**
 * @version v1
 * @summary Audits UCurveFloat FRichCurveKey tangent modes and slopes to flag unintentional broken tangents and severe overshoot cliffs.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:CurveAuthoring
 *
 * check-curve-float-tangent-discontinuities
 */
/**
 * @begin check-curve-float-tangent-discontinuities
 * @summary Inspects ArriveTangent, LeaveTangent, InterpMode, and TangentMode on cubic UCurveFloat keys to surface steep discontinuities.
 * @topic CodeMode
 */
const float32 MaxTangentDelta = 15.0f;
const float32 MaxAbsoluteSlope = 50.0f;

TArray<FAssetData> Assets;
IAssetRegistry::GetAssetsByPath(FName("/Game"), Assets, true);

FJsonArray Discontinuities;
int32 ScannedCurves = 0;

for (int32 Index = 0; Index < Assets.Num(); ++Index)
{
	FAssetData Asset = Assets[Index];
	if (Asset.AssetClassPath.AssetName != FName("CurveFloat"))
	{
		continue;
	}

	UCurveFloat Curve = Cast<UCurveFloat>(Asset.GetAsset());
	if (Curve == nullptr)
	{
		continue;
	}

	ScannedCurves += 1;
	TArray<FRichCurveKey> Keys = Curve.FloatCurve.GetConstRefOfKeys();
	for (int32 KIdx = 0; KIdx < Keys.Num(); ++KIdx)
	{
		FRichCurveKey Key = Keys[KIdx];
		if (Key.InterpMode != ERichCurveInterpMode::RCIM_Cubic)
		{
			continue;
		}

		float32 TangentGap = FMath::Abs(Key.LeaveTangent - Key.ArriveTangent);
		bool bBrokenCliff = Key.TangentMode == ERichCurveTangentMode::RCTM_Break && TangentGap > MaxTangentDelta;
		bool bExtremeSlope = FMath::Abs(Key.ArriveTangent) > MaxAbsoluteSlope || FMath::Abs(Key.LeaveTangent) > MaxAbsoluteSlope;

		if (bBrokenCliff || bExtremeSlope)
		{
			FJsonObject Entry;
			Entry.SetStringField("curvePath", Curve.GetPathName());
			Entry.SetNumberField("keyIndex", KIdx);
			Entry.SetNumberField("time", Key.Time);
			Entry.SetNumberField("arriveTangent", Key.ArriveTangent);
			Entry.SetNumberField("leaveTangent", Key.LeaveTangent);
			Entry.SetBoolField("brokenCliff", bBrokenCliff);
			Entry.SetBoolField("extremeSlope", bExtremeSlope);
			Discontinuities.AddObject(Entry);
		}
	}
}

FJsonObject Report;
Report.SetNumberField("scannedCurves", ScannedCurves);
Report.SetNumberField("maxTangentDelta", MaxTangentDelta);
Report.SetNumberField("maxAbsoluteSlope", MaxAbsoluteSlope);
Report.SetNumberField("discontinuityCount", Discontinuities.Num());
Report.SetArrayField("discontinuities", Discontinuities);

if (Discontinuities.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Detected {} tangent discontinuities or extreme slopes across {} UCurveFloat assets.", Discontinuities.Num(), ScannedCurves);
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "All cubic tangents across {} UCurveFloat assets are smooth and within slope limits.", ScannedCurves);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
