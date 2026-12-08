/**
 * @version v1
 * @summary Verifies AnimMontage slot tracks belong to registered skeleton slot groups and flags cross-group conflicts.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:AnimAudioNiagara
 *
 * check-montage-slot-group-alignment
 */
/**
 * @begin check-montage-slot-group-alignment
 * @summary Checks UAnimMontage SlotAnimTracks against USkeleton::GetSlotGroupName to catch unregistered slot names or mixed-group montages.
 * @topic CodeMode
 */
TArray<FAssetData> Assets;
IAssetRegistry::GetAssetsByPath(FName("/Game/Animations"), Assets, true);

int32 ScannedMontages = 0;
FJsonArray Violations;

for (int32 Index = 0; Index < Assets.Num(); ++Index)
{
	UAnimMontage Montage = Cast<UAnimMontage>(Assets[Index].GetAsset());
	if (Montage == nullptr)
	{
		continue;
	}

	USkeleton Skeleton = Montage.GetSkeleton();
	if (Skeleton == nullptr)
	{
		continue;
	}

	ScannedMontages += 1;
	TArray<FSlotAnimationTrack> Tracks = Montage.SlotAnimTracks;
	FName PrimaryGroup = NAME_None;
	FJsonArray UnregisteredSlots;
	bool bMixedGroups = false;

	for (int32 TrackIdx = 0; TrackIdx < Tracks.Num(); ++TrackIdx)
	{
		FName SlotName = Tracks[TrackIdx].SlotName;
		if (!Skeleton.ContainsSlotName(SlotName))
		{
			UnregisteredSlots.AddString(FString::Format("{}", SlotName));
			continue;
		}

		FName GroupName = Skeleton.GetSlotGroupName(SlotName);
		if (PrimaryGroup == NAME_None)
		{
			PrimaryGroup = GroupName;
		}
		else if (GroupName != PrimaryGroup)
		{
			bMixedGroups = true;
		}
	}

	if (UnregisteredSlots.Num() > 0 || bMixedGroups || Tracks.Num() == 0)
	{
		FJsonObject Entry;
		Entry.SetStringField("montage", Montage.GetPathName());
		Entry.SetNumberField("slotTrackCount", Tracks.Num());
		Entry.SetStringField("primaryGroup", FString::Format("{}", PrimaryGroup));
		Entry.SetBoolField("mixedSlotGroups", bMixedGroups);
		Entry.SetArrayField("unregisteredSlots", UnregisteredSlots);
		Violations.AddObject(Entry);
	}
}

FJsonObject Report;
Report.SetNumberField("scannedMontages", ScannedMontages);
Report.SetNumberField("violationCount", Violations.Num());
Report.SetArrayField("violations", Violations);

UE_LOGFMT(LogAngelscript, Log, "Audited slot groups across {} montages; detected {} slot alignment issues.", ScannedMontages, Violations.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
