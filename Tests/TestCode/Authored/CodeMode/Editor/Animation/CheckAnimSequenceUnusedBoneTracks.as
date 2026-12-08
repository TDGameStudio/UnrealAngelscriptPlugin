/**
 * @version v1
 * @summary Finds stale animation bone tracks in IAnimationDataModel that no longer exist on the owning skeleton.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:AnimAudioNiagara
 *
 * check-anim-sequence-unused-bone-tracks
 */
/**
 * @begin check-anim-sequence-unused-bone-tracks
 * @summary Compares bone track names in UAnimSequence IAnimationDataModel against FReferenceSkeleton to detect orphaned tracks from renamed rig joints.
 * @topic CodeMode
 */
TArray<FAssetData> Assets;
IAssetRegistry::GetAssetsByPath(FName("/Game/Animations"), Assets, true);

int32 ScannedCount = 0;
int32 TotalOrphanTracks = 0;
FJsonArray SequencesWithOrphans;

for (int32 Index = 0; Index < Assets.Num(); ++Index)
{
	UAnimSequence Seq = Cast<UAnimSequence>(Assets[Index].GetAsset());
	if (Seq == nullptr)
	{
		continue;
	}

	USkeleton Skeleton = Seq.GetSkeleton();
	IAnimationDataModel DataModel = Seq.GetDataModel();
	if (Skeleton == nullptr || DataModel == nullptr)
	{
		continue;
	}

	ScannedCount += 1;
	FReferenceSkeleton RefSkel = Skeleton.GetReferenceSkeleton();
	TArray<FName> TrackNames;
	DataModel.GetBoneTrackNames(TrackNames);

	FJsonArray OrphanTracks;
	for (int32 TrackIdx = 0; TrackIdx < TrackNames.Num(); ++TrackIdx)
	{
		FName TrackName = TrackNames[TrackIdx];
		if (RefSkel.FindBoneIndex(TrackName) == INDEX_NONE)
		{
			OrphanTracks.AddString(FString::Format("{}", TrackName));
			TotalOrphanTracks += 1;
		}
	}

	if (OrphanTracks.Num() > 0)
	{
		FJsonObject Entry;
		Entry.SetStringField("sequence", Seq.GetPathName());
		Entry.SetStringField("skeleton", Skeleton.GetPathName());
		Entry.SetNumberField("totalTracks", TrackNames.Num());
		Entry.SetNumberField("orphanTrackCount", OrphanTracks.Num());
		Entry.SetArrayField("orphanTracks", OrphanTracks);
		SequencesWithOrphans.AddObject(Entry);
	}
}

FJsonObject Report;
Report.SetNumberField("scannedSequences", ScannedCount);
Report.SetNumberField("totalOrphanTracks", TotalOrphanTracks);
Report.SetNumberField("affectedSequenceCount", SequencesWithOrphans.Num());
Report.SetArrayField("affectedSequences", SequencesWithOrphans);

UE_LOGFMT(LogAngelscript, Log, "Checked {} sequences; found {} stale bone tracks across {} assets.", ScannedCount, TotalOrphanTracks, SequencesWithOrphans.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
