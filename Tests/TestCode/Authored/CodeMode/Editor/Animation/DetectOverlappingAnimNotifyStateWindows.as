/**
 * @version v1
 * @summary Detects overlapping UAnimNotifyState windows of the same class and notify spans extending past montage length.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:AnimAudioNiagara
 *
 * detect-overlapping-anim-notify-state-windows
 */
/**
 * @begin detect-overlapping-anim-notify-state-windows
 * @summary Compares start and end times of UAnimNotifyState events on UAnimMontage assets to flag overlapping state windows and out-of-bounds durations.
 * @topic CodeMode
 */
TArray<FAssetData> Assets;
IAssetRegistry::GetAssetsByPath(FName("/Game/Animations"), Assets, true);

int32 ScannedMontages = 0;
FJsonArray Findings;

for (int32 Index = 0; Index < Assets.Num(); ++Index)
{
	UAnimMontage Montage = Cast<UAnimMontage>(Assets[Index].GetAsset());
	if (Montage == nullptr)
	{
		continue;
	}

	ScannedMontages += 1;
	float32 PlayLen = Montage.GetPlayLength();
	TArray<FAnimNotifyEvent> Events = Montage.Notifies;

	TArray<FString> StateClasses;
	TArray<float32> StartTimes;
	TArray<float32> EndTimes;

	for (int32 EvIdx = 0; EvIdx < Events.Num(); ++EvIdx)
	{
		if (Events[EvIdx].NotifyStateClass == nullptr)
		{
			continue;
		}

		StateClasses.Add(Events[EvIdx].NotifyStateClass.GetClass().GetName());
		StartTimes.Add(Events[EvIdx].GetTriggerTime());
		EndTimes.Add(Events[EvIdx].GetEndTriggerTime());
	}

	int32 OverlapCount = 0;
	int32 OutOfBoundsCount = 0;
	for (int32 A = 0; A < StateClasses.Num(); ++A)
	{
		if (EndTimes[A] > PlayLen + 0.01 || EndTimes[A] <= StartTimes[A])
		{
			OutOfBoundsCount += 1;
		}

		for (int32 B = A + 1; B < StateClasses.Num(); ++B)
		{
			if (StateClasses[A] == StateClasses[B])
			{
				bool bOverlaps = (StartTimes[A] < EndTimes[B]) && (StartTimes[B] < EndTimes[A]);
				if (bOverlaps)
				{
					OverlapCount += 1;
				}
			}
		}
	}

	if (OverlapCount > 0 || OutOfBoundsCount > 0)
	{
		FJsonObject Entry;
		Entry.SetStringField("montage", Montage.GetPathName());
		Entry.SetNumberField("notifyStateCount", StateClasses.Num());
		Entry.SetNumberField("sameClassOverlaps", OverlapCount);
		Entry.SetNumberField("outOfBoundsWindows", OutOfBoundsCount);
		Findings.AddObject(Entry);
		UE_LOGFMT(LogAngelscript, Warning, "Montage {} has {} overlapping notify state windows and {} out-of-bounds spans.", Montage.GetName(), OverlapCount, OutOfBoundsCount);
	}
}

FJsonObject Report;
Report.SetNumberField("scannedMontages", ScannedMontages);
Report.SetNumberField("findingCount", Findings.Num());
Report.SetArrayField("findings", Findings);

UE_LOGFMT(LogAngelscript, Log, "Audited AnimNotifyState spans across {} montages; flagged {} assets.", ScannedMontages, Findings.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
