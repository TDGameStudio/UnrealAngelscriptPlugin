/**
 * @version v1
 * @summary Audits UMovieSceneMediaTrack sections inside Level Sequences for missing MediaTexture targets, empty sources, or negative start offsets.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:MediaTakeRecorder
 *
 * check-sequencer-media-track-section-trim-rate
 */
/**
 * @begin check-sequencer-media-track-section-trim-rate
 * @summary Scans project ULevelSequence assets for media track sections with null UMediaSource, unbound UMediaTexture, or invalid frame trims.
 * @topic CodeMode
 */
TArray<FAssetData> SequenceAssets;
IAssetRegistry::GetAssetsByClass(FTopLevelAssetPath(FName("/Script/LevelSequence"), FName("LevelSequence")), SequenceAssets);

FJsonArray BrokenSections;
int32 InspectedSequences = 0;
int32 InspectedMediaSections = 0;

for (int32 Index = 0; Index < SequenceAssets.Num(); ++Index)
{
	FString PackageStr = FString::Format("{}", SequenceAssets[Index].PackageName);
	if (!PackageStr.StartsWith("/Game/"))
	{
		continue;
	}

	UObject Seq = SequenceAssets[Index].GetAsset();
	if (Seq == nullptr)
	{
		continue;
	}

	InspectedSequences += 1;
	int32 SectionCount = MediaAudit::GetSequenceMediaSectionCount(Seq);
	for (int32 SecIdx = 0; SecIdx < SectionCount; ++SecIdx)
	{
		InspectedMediaSections += 1;
		bool bHasSource = MediaAudit::HasMediaSectionSource(Seq, SecIdx);
		bool bHasTexture = MediaAudit::HasMediaSectionTargetTexture(Seq, SecIdx);
		float32 StartOffsetSec = MediaAudit::GetMediaSectionStartOffsetSeconds(Seq, SecIdx);
		float32 DurationSec = MediaAudit::GetMediaSectionDurationSeconds(Seq, SecIdx);

		if (!bHasSource || !bHasTexture || StartOffsetSec < 0.0f || DurationSec <= 0.0f)
		{
			FJsonObject Entry;
			Entry.SetStringField("sequencePath", Seq.GetPathName());
			Entry.SetNumberField("sectionIndex", SecIdx);
			Entry.SetBoolField("hasMediaSource", bHasSource);
			Entry.SetBoolField("hasMediaTexture", bHasTexture);
			Entry.SetNumberField("startOffsetSeconds", StartOffsetSec);
			Entry.SetNumberField("durationSeconds", DurationSec);
			BrokenSections.AddObject(Entry);
		}
	}
}

FJsonObject Report;
Report.SetNumberField("inspectedSequences", InspectedSequences);
Report.SetNumberField("inspectedMediaSections", InspectedMediaSections);
Report.SetNumberField("brokenSectionCount", BrokenSections.Num());
Report.SetArrayField("brokenSections", BrokenSections);

if (BrokenSections.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Sequencer media audit found {} broken UMovieSceneMediaSection entries across {} sequences.", BrokenSections.Num(), InspectedSequences);
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "Verified {} Sequencer media sections across {} Level Sequences.", InspectedMediaSections, InspectedSequences);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
