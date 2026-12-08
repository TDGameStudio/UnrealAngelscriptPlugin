/**
 * @version v1
 * @summary Audits authored footstep and pivot sync markers on locomotion animations for canonical naming and chronological ordering.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:AnimAudioNiagara
 *
 * check-montage-sync-markers-and-naming
 */
/**
 * @begin check-montage-sync-markers-and-naming
 * @summary Validates AuthoredSyncMarkers on UAnimSequence locomotion clips against allowed marker names and flags duplicate or out-of-bounds marker times.
 * @topic CodeMode
 */
TArray<FName> AllowedMarkers;
AllowedMarkers.Add(FName("LeftFootDown"));
AllowedMarkers.Add(FName("RightFootDown"));
AllowedMarkers.Add(FName("LeftFootUp"));
AllowedMarkers.Add(FName("RightFootUp"));
AllowedMarkers.Add(FName("PivotApex"));

TArray<FAssetData> Assets;
IAssetRegistry::GetAssetsByPath(FName("/Game/Animations/Locomotion"), Assets, true);

int32 ScannedClips = 0;
FJsonArray Issues;

for (int32 Index = 0; Index < Assets.Num(); ++Index)
{
	UAnimSequence Seq = Cast<UAnimSequence>(Assets[Index].GetAsset());
	if (Seq == nullptr)
	{
		continue;
	}

	ScannedClips += 1;
	TArray<FAnimSyncMarker> Markers = Seq.AuthoredSyncMarkers;
	float32 PlayLen = Seq.GetPlayLength();
	FJsonArray UnknownNames;
	int32 OutOfRangeCount = 0;
	int32 DuplicateTimeCount = 0;

	for (int32 MIdx = 0; MIdx < Markers.Num(); ++MIdx)
	{
		FAnimSyncMarker Marker = Markers[MIdx];
		if (!AllowedMarkers.Contains(Marker.MarkerName))
		{
			UnknownNames.AddString(FString::Format("{}", Marker.MarkerName));
		}

		if (Marker.Time < 0.0 || Marker.Time > PlayLen + 0.001)
		{
			OutOfRangeCount += 1;
		}

		if (MIdx > 0 && FMath::IsNearlyEqual(Marker.Time, Markers[MIdx - 1].Time, 0.005))
		{
			DuplicateTimeCount += 1;
		}
	}

	if (UnknownNames.Num() > 0 || OutOfRangeCount > 0 || DuplicateTimeCount > 0)
	{
		FJsonObject Entry;
		Entry.SetStringField("sequence", Seq.GetPathName());
		Entry.SetNumberField("markerCount", Markers.Num());
		Entry.SetArrayField("unknownMarkerNames", UnknownNames);
		Entry.SetNumberField("outOfRangeMarkers", OutOfRangeCount);
		Entry.SetNumberField("duplicateTimeMarkers", DuplicateTimeCount);
		Issues.AddObject(Entry);
	}
}

FJsonObject Report;
Report.SetNumberField("scannedLocomotionClips", ScannedClips);
Report.SetNumberField("issueCount", Issues.Num());
Report.SetArrayField("issues", Issues);

UE_LOGFMT(LogAngelscript, Log, "Audited sync markers across {} locomotion clips; found {} clips with naming or timing defects.", ScannedClips, Issues.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
