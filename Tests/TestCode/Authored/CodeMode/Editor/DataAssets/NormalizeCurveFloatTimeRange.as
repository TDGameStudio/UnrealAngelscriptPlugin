/**
 * @version v1
 * @summary Normalizes UCurveFloat key timestamps into the unit [0.0, 1.0] domain and recomputes smooth auto-tangents inside a transaction.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:Mutate
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:CurveAuthoring
 *
 * normalize-curve-float-time-range
 */
/**
 * @begin normalize-curve-float-time-range
 * @summary Remaps out-of-domain UCurveFloat keys under /Game/Curves/Normalized into [0.0, 1.0] and invokes FRichCurve::AutoSetTangents.
 * @topic CodeMode
 */
TArray<FAssetData> Assets;
IAssetRegistry::GetAssetsByPath(FName("/Game/Curves/Normalized"), Assets, true);

FJsonArray RemappedCurves;
int32 ScannedCurves = 0;
int32 SkippedSingleKey = 0;

FScopedTransaction Transaction(FText::FromString("Normalize UCurveFloat Time Domains"));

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
	if (Keys.Num() < 2)
	{
		SkippedSingleKey += 1;
		continue;
	}

	float32 MinTime = Keys[0].Time;
	float32 MaxTime = Keys[Keys.Num() - 1].Time;
	float32 Span = MaxTime - MinTime;
	if (Span <= 0.0001f)
	{
		continue;
	}

	if (FMath::Abs(MinTime) <= 0.0001f && FMath::Abs(MaxTime - 1.0f) <= 0.0001f)
	{
		continue;
	}

	Curve.Modify();
	for (int32 KIdx = 0; KIdx < Keys.Num(); ++KIdx)
	{
		FKeyHandle Handle = Curve.FloatCurve.FindKey(Keys[KIdx].Time);
		float32 NormalizedTime = (Keys[KIdx].Time - MinTime) / Span;
		Curve.FloatCurve.SetKeyTime(Handle, NormalizedTime);
	}
	Curve.FloatCurve.AutoSetTangents(0.0f);
	Curve.MarkPackageDirty();

	FJsonObject Entry;
	Entry.SetStringField("curvePath", Curve.GetPathName());
	Entry.SetNumberField("oldMinTime", MinTime);
	Entry.SetNumberField("oldMaxTime", MaxTime);
	Entry.SetNumberField("keyCount", Keys.Num());
	RemappedCurves.AddObject(Entry);
}

FJsonObject Report;
Report.SetNumberField("scannedCurves", ScannedCurves);
Report.SetNumberField("remappedCount", RemappedCurves.Num());
Report.SetNumberField("skippedSingleKeyCount", SkippedSingleKey);
Report.SetArrayField("remappedCurves", RemappedCurves);

UE_LOGFMT(LogAngelscript, Log, "Normalized time domains on {} of {} UCurveFloat assets.", RemappedCurves.Num(), ScannedCurves);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
