/**
 * @version v1
 * @summary Detects animation sequences with extreme or negative playback rate scales and normalizes out-of-policy combat clips to 1.0.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Cap:AnimAudioNiagara
 *
 * batch-normalize-anim-sequence-rate-scale
 */
/**
 * @begin batch-normalize-anim-sequence-rate-scale
 * @summary Audits UAnimSequence RateScale values under /Game/Animations/Combat and resets values outside [0.25, 3.0] back to 1.0 with Modify().
 * @topic CodeMode
 */
TArray<FAssetData> Assets;
AssetRegistry::GetAssetsByPath(n"/Game/Animations/Combat", Assets, true);

float32 MinAllowedRate = 0.25;
float32 MaxAllowedRate = 3.0;
int32 ScannedCount = 0;
FJsonArray Normalized;

for (int32 Index = 0; Index < Assets.Num(); ++Index)
{
	UAnimSequence Seq = Cast<UAnimSequence>(Assets[Index].GetAsset());
	if (Seq == nullptr)
	{
		continue;
	}

	ScannedCount += 1;
	float32 Rate = Seq.RateScale;
	if (Rate < MinAllowedRate || Rate > MaxAllowedRate)
	{
		Seq.Modify();
		Seq.RateScale = 1.0;

		FJsonObject Entry;
		Entry.SetStringField("sequence", Seq.GetPathName());
		Entry.SetNumberField("previousRateScale", Rate);
		Entry.SetNumberField("newRateScale", Seq.RateScale);
		Normalized.AddObject(Entry);
		Warning(f"Reset out-of-policy RateScale ({Rate}) to 1.0 on {Seq.GetName()}.");
	}
}

FJsonObject Report;
Report.SetNumberField("scannedCombatSequences", ScannedCount);
Report.SetNumberField("normalizedCount", Normalized.Num());
Report.SetArrayField("normalized", Normalized);

Log(f"Checked {ScannedCount} combat anim sequences; normalized {Normalized.Num()} extreme RateScale values.");
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
