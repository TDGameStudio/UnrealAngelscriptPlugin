/**
 * @version v1
 * @summary Audits animation curve compression settings and detects zero-variance constant float curves in IAnimationDataModel.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:AnimAudioNiagara
 *
 * check-anim-curve-compression-constant-tracks
 */
/**
 * @begin check-anim-curve-compression-constant-tracks
 * @summary Inspects UAnimSequence CurveCompressionSettings and float curve key min/max variance to flag redundant constant curves wasting runtime evaluation.
 * @topic CodeMode
 */
TArray<FAssetData> Assets;
IAssetRegistry::GetAssetsByPath(FName("/Game/Animations"), Assets, true);

int32 ScannedCount = 0;
int32 MissingCurveCompressionCount = 0;
FJsonArray Findings;

for (int32 Index = 0; Index < Assets.Num(); ++Index)
{
	UAnimSequence Seq = Cast<UAnimSequence>(Assets[Index].GetAsset());
	if (Seq == nullptr)
	{
		continue;
	}

	IAnimationDataModel DataModel = Seq.GetDataModel();
	if (DataModel == nullptr)
	{
		continue;
	}

	ScannedCount += 1;
	bool bMissingCompression = (Seq.CurveCompressionSettings == nullptr);
	if (bMissingCompression)
	{
		MissingCurveCompressionCount += 1;
	}

	TArray<FFloatCurve> FloatCurves = DataModel.GetFloatCurves();
	FJsonArray ConstantZeroCurves;

	for (int32 CurveIdx = 0; CurveIdx < FloatCurves.Num(); ++CurveIdx)
	{
		FFloatCurve Curve = FloatCurves[CurveIdx];
		float32 MinVal = 0.0;
		float32 MaxVal = 0.0;
		Curve.FloatCurve.GetValueRange(MinVal, MaxVal);

		if (FMath::IsNearlyEqual(MinVal, MaxVal, 0.0001) && FMath::IsNearlyZero(MinVal, 0.0001))
		{
			ConstantZeroCurves.AddString(FString::Format("{}", Curve.GetName()));
		}
	}

	if (bMissingCompression || ConstantZeroCurves.Num() > 0)
	{
		FJsonObject Entry;
		Entry.SetStringField("sequence", Seq.GetPathName());
		Entry.SetBoolField("missingCurveCompression", bMissingCompression);
		Entry.SetNumberField("totalFloatCurves", FloatCurves.Num());
		Entry.SetNumberField("constantZeroCurveCount", ConstantZeroCurves.Num());
		Entry.SetArrayField("constantZeroCurves", ConstantZeroCurves);
		Findings.AddObject(Entry);
	}
}

FJsonObject Report;
Report.SetNumberField("scannedSequences", ScannedCount);
Report.SetNumberField("missingCurveCompressionCount", MissingCurveCompressionCount);
Report.SetNumberField("findingCount", Findings.Num());
Report.SetArrayField("findings", Findings);

UE_LOGFMT(LogAngelscript, Log, "Audited curve compression on {} sequences; {} have missing compression or constant zero tracks.", ScannedCount, Findings.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
