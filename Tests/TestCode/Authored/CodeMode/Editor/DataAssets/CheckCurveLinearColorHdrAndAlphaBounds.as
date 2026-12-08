/**
 * @version v1
 * @summary Audits UCurveLinearColor RGBA channels for negative RGB values, out-of-range alpha keys, and excessive HDR luminance spikes.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:CurveAuthoring
 *
 * check-curve-linear-color-hdr-and-alpha-bounds
 */
/**
 * @begin check-curve-linear-color-hdr-and-alpha-bounds
 * @summary Evaluates UCurveLinearColor RGBA FloatCurves to catch invalid negative colors, alpha outside [0, 1], and extreme HDR intensities.
 * @topic CodeMode
 */
const float32 MaxHdrChannelValue = 20.0f;

TArray<FAssetData> Assets;
IAssetRegistry::GetAssetsByPath(FName("/Game"), Assets, true);

FJsonArray Violations;
int32 ScannedColorCurves = 0;

for (int32 Index = 0; Index < Assets.Num(); ++Index)
{
	FAssetData Asset = Assets[Index];
	if (Asset.AssetClassPath.AssetName != FName("CurveLinearColor"))
	{
		continue;
	}

	UCurveLinearColor ColorCurve = Cast<UCurveLinearColor>(Asset.GetAsset());
	if (ColorCurve == nullptr)
	{
		continue;
	}

	ScannedColorCurves += 1;
	bool bHasNegativeRgb = false;
	bool bHasExtremeHdr = false;
	bool bHasInvalidAlpha = false;
	float32 PeakChannel = 0.0f;

	for (int32 ChIdx = 0; ChIdx < 4; ++ChIdx)
	{
		TArray<FRichCurveKey> Keys = ColorCurve.FloatCurves[ChIdx].GetConstRefOfKeys();
		for (int32 KIdx = 0; KIdx < Keys.Num(); ++KIdx)
		{
			float32 Val = Keys[KIdx].Value;
			if (ChIdx < 3)
			{
				if (Val < 0.0f)
				{
					bHasNegativeRgb = true;
				}
				if (Val > MaxHdrChannelValue)
				{
					bHasExtremeHdr = true;
				}
				if (Val > PeakChannel)
				{
					PeakChannel = Val;
				}
			}
			else
			{
				if (Val < 0.0f || Val > 1.0f)
				{
					bHasInvalidAlpha = true;
				}
			}
		}
	}

	if (bHasNegativeRgb || bHasExtremeHdr || bHasInvalidAlpha)
	{
		FJsonObject Entry;
		Entry.SetStringField("curvePath", ColorCurve.GetPathName());
		Entry.SetBoolField("negativeRgb", bHasNegativeRgb);
		Entry.SetBoolField("extremeHdr", bHasExtremeHdr);
		Entry.SetBoolField("invalidAlpha", bHasInvalidAlpha);
		Entry.SetNumberField("peakRgbChannel", PeakChannel);
		Violations.AddObject(Entry);
	}
}

FJsonObject Report;
Report.SetNumberField("scannedColorCurves", ScannedColorCurves);
Report.SetNumberField("maxHdrChannelValue", MaxHdrChannelValue);
Report.SetNumberField("violationCount", Violations.Num());
Report.SetArrayField("violations", Violations);

if (Violations.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Found {} UCurveLinearColor assets violating RGB/HDR/alpha bounds across {} curves.", Violations.Num(), ScannedColorCurves);
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "All {} UCurveLinearColor assets passed RGB, HDR, and alpha range validation.", ScannedColorCurves);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
