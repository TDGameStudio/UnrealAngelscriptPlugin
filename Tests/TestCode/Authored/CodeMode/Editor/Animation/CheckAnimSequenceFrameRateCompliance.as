/**
 * @version v1
 * @summary Audits animation sequence sample frame rates via IAnimationDataModel to enforce 30fps or 60fps project standards.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:AnimAudioNiagara
 *
 * check-anim-sequence-frame-rate-compliance
 */
/**
 * @begin check-anim-sequence-frame-rate-compliance
 * @summary Reads IAnimationDataModel::GetFrameRate on UAnimSequence assets to flag non-standard rates such as 24fps, 29.97fps, or 120fps mocap imports.
 * @topic CodeMode
 */
TArray<FAssetData> Assets;
IAssetRegistry::GetAssetsByPath(FName("/Game/Animations"), Assets, true);

int32 ScannedSequences = 0;
TMap<FString, int32> RateHistogram;
FJsonArray NonCompliant;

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

	ScannedSequences += 1;
	FFrameRate Rate = DataModel.GetFrameRate();
	FString RateKey = FString::Format("{}/{}", Rate.Numerator, Rate.Denominator);
	int32 PrevCount = 0;
	if (RateHistogram.Find(RateKey, PrevCount))
	{
		RateHistogram.Add(RateKey, PrevCount + 1);
	}
	else
	{
		RateHistogram.Add(RateKey, 1);
	}

	bool bIs30 = (Rate.Numerator == 30 && Rate.Denominator == 1);
	bool bIs60 = (Rate.Numerator == 60 && Rate.Denominator == 1);
	if (!bIs30 && !bIs60)
	{
		FJsonObject Entry;
		Entry.SetStringField("sequence", Seq.GetPathName());
		Entry.SetNumberField("numerator", Rate.Numerator);
		Entry.SetNumberField("denominator", Rate.Denominator);
		Entry.SetNumberField("frameCount", DataModel.GetNumberOfFrames());
		Entry.SetNumberField("playLength", DataModel.GetPlayLength());
		NonCompliant.AddObject(Entry);
		UE_LOGFMT(LogAngelscript, Warning, "Non-standard animation frame rate {} on {}.", RateKey, Seq.GetPathName());
	}
}

FJsonObject HistogramJson;
for (auto& __Pair : RateHistogram)
{
	auto RateLabel = __Pair.Key;
	auto Count = __Pair.Value;
	HistogramJson.SetNumberField(RateLabel, Count);
}

FJsonObject Report;
Report.SetNumberField("scannedSequences", ScannedSequences);
Report.SetNumberField("nonCompliantCount", NonCompliant.Num());
Report.SetObjectField("rateHistogram", HistogramJson);
Report.SetArrayField("nonCompliant", NonCompliant);

UE_LOGFMT(LogAngelscript, Log, "Audited frame rates across {} anim sequences; {} use non-standard rates.", ScannedSequences, NonCompliant.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
