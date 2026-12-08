/**
 * @version v1
 * @summary Audits SoundCue node graphs for WavePlayer nodes with null or unresolved SoundWave references.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:AnimAudioNiagara
 * @topic Cap:ClangAutoBind
 *
 * check-sound-cue-broken-wave-player-nodes
 */
/**
 * @begin check-sound-cue-broken-wave-player-nodes
 * @summary Walks USoundCue AllNodes arrays and reports USoundNodeWavePlayer instances missing a valid SoundWave asset.
 * @topic CodeMode
 */
TArray<FAssetData> Assets;
IAssetRegistry::GetAssetsByPath(FName("/Game/Audio"), Assets, true);

FJsonArray BrokenCues;
int32 ScannedCues = 0;
int32 TotalBrokenPlayers = 0;

for (int32 Index = 0; Index < Assets.Num(); ++Index)
{
	USoundCue Cue = Cast<USoundCue>(Assets[Index].GetAsset());
	if (Cue == nullptr)
	{
		continue;
	}

	ScannedCues += 1;
	int32 MissingInCue = 0;
	FJsonArray NodeNames;

	for (int32 NodeIdx = 0; NodeIdx < Cue.AllNodes.Num(); ++NodeIdx)
	{
		USoundNodeWavePlayer Player = Cast<USoundNodeWavePlayer>(Cue.AllNodes[NodeIdx]);
		if (Player == nullptr)
		{
			continue;
		}

		if (Player.GetSoundWave() == nullptr)
		{
			MissingInCue += 1;
			TotalBrokenPlayers += 1;
			NodeNames.AddString(Player.GetName());
		}
	}

	if (MissingInCue > 0 || Cue.FirstNode == nullptr)
	{
		FJsonObject Entry;
		Entry.SetStringField("soundCue", Cue.GetPathName());
		Entry.SetBoolField("emptyFirstNode", Cue.FirstNode == nullptr);
		Entry.SetNumberField("brokenWavePlayerCount", MissingInCue);
		Entry.SetArrayField("brokenNodes", NodeNames);
		BrokenCues.AddObject(Entry);
	}
}

FJsonObject Report;
Report.SetNumberField("scannedSoundCues", ScannedCues);
Report.SetNumberField("brokenCueCount", BrokenCues.Num());
Report.SetNumberField("totalBrokenWavePlayers", TotalBrokenPlayers);
Report.SetArrayField("brokenCues", BrokenCues);

if (BrokenCues.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Detected {} SoundCues with empty outputs or broken WavePlayer nodes.", BrokenCues.Num());
}
UE_LOGFMT(LogAngelscript, Log, "Audited {} SoundCues; found {} broken WavePlayer nodes.", ScannedCues, TotalBrokenPlayers);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
