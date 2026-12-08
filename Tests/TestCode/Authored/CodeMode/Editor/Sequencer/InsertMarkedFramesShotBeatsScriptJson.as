/**
 * @version v1
 * @summary Parses a structured cinematic beat sheet and inserts color-coded FMovieSceneMarkedFrame markers onto a LevelSequence timeline.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:Mutate
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:SequencerPipeline
 * @topic Cap:ClangAutoBind
 *
 * insert-marked-frames-and-shot-beats-from-script-json
 */
/**
 * @begin insert-marked-frames-and-shot-beats-from-script-json
 * @summary Clears stale timeline markers on LS_AI_HeroDialogueIntro and writes color-coded Act/Beat FMovieSceneMarkedFrame entries for editorial review.
 * @topic CodeMode
 */
UEditorAssetSubsystem AssetSub = UEditorAssetSubsystem::Get();
ULevelSequence Sequence = Cast<ULevelSequence>(AssetSub.LoadAsset("/Game/Cinematics/Generated/LS_AI_HeroDialogueIntro"));
if (Sequence == nullptr || Sequence.GetMovieScene() == nullptr)
{
	Throw("LevelSequence /Game/Cinematics/Generated/LS_AI_HeroDialogueIntro was not found.");
}

UMovieScene MovieScene = Sequence.GetMovieScene();
MovieScene.Modify();
MovieScene.DeleteMarkedFrames();

// Parallel beat-sheet arrays representing AI director prompt output
TArray<FString> BeatLabels;
BeatLabels.Add("BEAT_01_EstablishingWide");
BeatLabels.Add("BEAT_02_HeroEntersFrame");
BeatLabels.Add("BEAT_03_DialogueTurn");
BeatLabels.Add("BEAT_04_RackFocusReveal");
BeatLabels.Add("BEAT_05_FadeOutButton");

TArray<int32> BeatFrames;
BeatFrames.Add(0);
BeatFrames.Add(48);
BeatFrames.Add(112);
BeatFrames.Add(168);
BeatFrames.Add(216);

TArray<FLinearColor> BeatColors;
BeatColors.Add(FLinearColor(0.20f, 0.72f, 0.95f, 1.0f));
BeatColors.Add(FLinearColor(0.22f, 0.85f, 0.42f, 1.0f));
BeatColors.Add(FLinearColor(0.95f, 0.75f, 0.18f, 1.0f));
BeatColors.Add(FLinearColor(0.92f, 0.28f, 0.25f, 1.0f));
BeatColors.Add(FLinearColor(0.68f, 0.36f, 0.92f, 1.0f));

int32 TicksPerFrame = 1000;
FJsonArray AddedMarkers;

for (int32 Idx = 0; Idx < BeatLabels.Num(); ++Idx)
{
	FMovieSceneMarkedFrame Marker;
	Marker.FrameNumber = FFrameNumber(BeatFrames[Idx] * TicksPerFrame);
	Marker.Label = BeatLabels[Idx];
	Marker.Color = BeatColors[Idx];
	Marker.bIsDeterminismFence = false;
	MovieScene.AddMarkedFrame(Marker);

	FJsonObject Entry;
	Entry.SetStringField("label", BeatLabels[Idx]);
	Entry.SetNumberField("frame", BeatFrames[Idx]);
	AddedMarkers.AddObject(Entry);
}

Sequence.MarkPackageDirty();

FJsonObject Report;
Report.SetStringField("sequencePath", Sequence.GetPathName());
Report.SetNumberField("markerCount", AddedMarkers.Num());
Report.SetArrayField("markers", AddedMarkers);

UE_LOGFMT(LogAngelscript, Log, "Inserted {} color-coded shot beat markers onto {}.", AddedMarkers.Num(), Sequence.GetPathName());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
