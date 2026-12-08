/**
 * @version v1
 * @summary Audits LevelSequence possessable object bindings against the active editor world to detect broken red tracks.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorHybrid
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:SequencerPipeline
 * @topic Cap:ClangAutoBind
 *
 * check-seq-broken-possessable-bindings
 */
/**
 * @begin check-seq-broken-possessable-bindings
 * @summary Resolves ULevelSequence possessable GUIDs in the current editor world and reports unresolved actor or component bindings.
 * @topic CodeMode
 */
UWorld EditorWorld = GetCurrentWorld();
if (EditorWorld == nullptr)
{
	Throw("No active editor world is loaded.");
}

TArray<FAssetData> Assets;
IAssetRegistry::GetAssetsByPath(FName("/Game/Cinematics"), Assets, true);

FJsonArray BrokenSequences;
int32 ScannedSequences = 0;
int32 TotalBrokenBindings = 0;

for (int32 Index = 0; Index < Assets.Num(); ++Index)
{
	ULevelSequence Sequence = Cast<ULevelSequence>(Assets[Index].GetAsset());
	if (Sequence == nullptr)
	{
		continue;
	}

	UMovieScene MovieScene = Sequence.GetMovieScene();
	if (MovieScene == nullptr)
	{
		continue;
	}

	ScannedSequences += 1;
	int32 PossessableCount = MovieScene.GetPossessableCount();
	FJsonArray UnresolvedTracks;

	for (int32 PosIdx = 0; PosIdx < PossessableCount; ++PosIdx)
	{
		FMovieScenePossessable Possessable = MovieScene.GetPossessable(PosIdx);
		FGuid BindingGuid = Possessable.GetGuid();
		TArray<UObject> ResolvedObjects;
		Sequence.LocateBoundObjects(BindingGuid, EditorWorld, ResolvedObjects);

		if (ResolvedObjects.Num() == 0)
		{
			TotalBrokenBindings += 1;
			FJsonObject BindJson;
			BindJson.SetStringField("bindingName", Possessable.GetName());
			BindJson.SetStringField("guid", BindingGuid.ToString());
			UnresolvedTracks.AddObject(BindJson);
		}
	}

	if (UnresolvedTracks.Num() > 0)
	{
		FJsonObject SeqEntry;
		SeqEntry.SetStringField("sequence", Sequence.GetPathName());
		SeqEntry.SetNumberField("possessableCount", PossessableCount);
		SeqEntry.SetNumberField("brokenBindingCount", UnresolvedTracks.Num());
		SeqEntry.SetArrayField("brokenBindings", UnresolvedTracks);
		BrokenSequences.AddObject(SeqEntry);
	}
}

FJsonObject Report;
Report.SetNumberField("scannedSequences", ScannedSequences);
Report.SetNumberField("sequencesWithBrokenBindings", BrokenSequences.Num());
Report.SetNumberField("totalBrokenBindings", TotalBrokenBindings);
Report.SetArrayField("brokenSequences", BrokenSequences);

UE_LOGFMT(LogAngelscript, Log, "Audited {} LevelSequences against {}; found {} broken possessable bindings.", ScannedSequences, EditorWorld.GetName(), TotalBrokenBindings);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
