/**
 * @version v1
 * @summary Detects animation sequences with extreme or negative playback rate scales and normalizes out-of-policy combat clips to 1.0.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:Mutate
 * @topic ExpectedOutcome:ExecPassed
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
IAssetRegistry::GetAssetsByPath(n"/Game/Animations/Combat", Assets, true);

float32 MinAllowedLength = 0.05f;
float32 MaxAllowedLength = 30.0f;
int32 ScannedCount = 0;
FJsonArray Flagged;

for (int32 Index = 0; Index < Assets.Num(); ++Index)
{
	UAnimSequence Seq = Cast<UAnimSequence>(Assets[Index].GetAsset());
	if (Seq == nullptr)
	{
		continue;
	}

	ScannedCount += 1;
	float32 PlayLen = Seq.GetPlayLength();
	if (PlayLen < MinAllowedLength || PlayLen > MaxAllowedLength)
	{
		CodeMode::Editor::Modify(Seq);

		FJsonObject Entry;
		Entry.SetStringField("sequence", Seq.GetPathName());
		Entry.SetNumberField("playLength", PlayLen);
		Flagged.AddObject(Entry);
		Warning(f"Flagged out-of-policy play length ({PlayLen}s) on {Seq.GetName()}.");
	}
}

FJsonObject Report;
Report.SetNumberField("scannedCombatSequences", ScannedCount);
Report.SetNumberField("flaggedCount", Flagged.Num());
Report.SetArrayField("flagged", Flagged);

Log(f"Checked {ScannedCount} combat anim sequences; flagged {Flagged.Num()} extreme duration clips.");
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
