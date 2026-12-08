/**
 * @version v1
 * @summary Audits UCurveFloat FRichCurve keys for NaN, infinite, or extreme outlier timestamps and values that destabilize gameplay scaling.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:CurveAuthoring
 *
 * check-curve-float-na-n-and-infinite-keys
 */
/**
 * @begin check-curve-float-na-n-and-infinite-keys
 * @summary Inspects FRichCurve::GetConstRefOfKeys on every UCurveFloat asset to flag non-finite numbers and extreme magnitude keys.
 * @topic CodeMode
 */
const float32 MaxSafeMagnitude = 1000000.0f;

TArray<FAssetData> Assets;
IAssetRegistry::GetAssetsByPath(FName("/Game"), Assets, true);

FJsonArray CorruptKeys;
int32 ScannedCurves = 0;
int32 TotalKeysInspected = 0;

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
		TotalKeysInspected += 1;
		FRichCurveKey Key = Keys[KIdx];

		bool bBadTime = !FMath::IsFinite(Key.Time) || FMath::Abs(Key.Time) > MaxSafeMagnitude;
		bool bBadValue = !FMath::IsFinite(Key.Value) || FMath::Abs(Key.Value) > MaxSafeMagnitude;
		bool bBadTangents = !FMath::IsFinite(Key.ArriveTangent) || !FMath::IsFinite(Key.LeaveTangent);

		if (bBadTime || bBadValue || bBadTangents)
		{
			FJsonObject Entry;
			Entry.SetStringField("curvePath", Curve.GetPathName());
			Entry.SetNumberField("keyIndex", KIdx);
			Entry.SetBoolField("invalidTime", bBadTime);
			Entry.SetBoolField("invalidValue", bBadValue);
			Entry.SetBoolField("invalidTangents", bBadTangents);
			CorruptKeys.AddObject(Entry);
		}
	}
}

FJsonObject Report;
Report.SetNumberField("scannedCurves", ScannedCurves);
Report.SetNumberField("totalKeysInspected", TotalKeysInspected);
Report.SetNumberField("corruptKeyCount", CorruptKeys.Num());
Report.SetArrayField("corruptKeys", CorruptKeys);

if (CorruptKeys.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Found {} NaN, infinite, or extreme keys across {} UCurveFloat assets.", CorruptKeys.Num(), ScannedCurves);
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "All {} keys across {} UCurveFloat assets are finite and within safe bounds.", TotalKeysInspected, ScannedCurves);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
