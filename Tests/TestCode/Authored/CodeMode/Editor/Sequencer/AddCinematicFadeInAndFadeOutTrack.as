/**
 * @version v1
 * @summary Adds a UMovieSceneFadeTrack to a LevelSequence with a 36-frame opening fade-in from black and a 48-frame closing fade-out with audio attenuation.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:Mutate
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:SequencerPipeline
 * @topic Cap:ClangAutoBind
 *
 * add-cinematic-fade-in-and-fade-out-track
 */
/**
 * @begin add-cinematic-fade-in-and-fade-out-track
 * @summary Inserts or replaces the master UMovieSceneFadeTrack on LS_AI_HeroDialogueIntro and keys linear opacity ramps at both ends of the playback range.
 * @topic CodeMode
 */
UEditorAssetSubsystem AssetSub = UEditorAssetSubsystem::Get();
ULevelSequence Sequence = Cast<ULevelSequence>(AssetSub.LoadAsset("/Game/Cinematics/Generated/LS_AI_HeroDialogueIntro"));
if (Sequence == nullptr || Sequence.GetMovieScene() == nullptr)
{
	Throw("LevelSequence /Game/Cinematics/Generated/LS_AI_HeroDialogueIntro could not be loaded.");
}

UMovieScene MovieScene = Sequence.GetMovieScene();
MovieScene.Modify();

TRange<FFrameNumber> PlaybackRange = MovieScene.GetPlaybackRange();
int32 StartTick = PlaybackRange.GetLowerBoundValue().GetValue();
int32 EndTick = PlaybackRange.GetUpperBoundValue().GetValue();
int32 TicksPerFrame = 1000;
int32 FadeInTicks = 36 * TicksPerFrame;
int32 FadeOutTicks = 48 * TicksPerFrame;

UMovieSceneFadeTrack FadeTrack = MovieScene.FindTrack<UMovieSceneFadeTrack>();
if (FadeTrack == nullptr)
{
	FadeTrack = MovieScene.AddTrack<UMovieSceneFadeTrack>();
}
FadeTrack.RemoveAllAnimationData();

UMovieSceneFadeSection FadeSection = Cast<UMovieSceneFadeSection>(FadeTrack.CreateNewSection());
FadeSection.SetRange(TRange<FFrameNumber>(FFrameNumber(StartTick), FFrameNumber(EndTick)));
FadeSection.FadeColor = FLinearColor::Black;
FadeSection.bFadeAudio = true;
FadeTrack.AddSection(FadeSection);

FMovieSceneFloatChannel FadeChannel = FadeSection.GetChannelProxy().GetChannel<FMovieSceneFloatChannel>(0);
FadeChannel.AddLinearKey(FFrameNumber(StartTick), 1.0f);
FadeChannel.AddLinearKey(FFrameNumber(StartTick + FadeInTicks), 0.0f);
FadeChannel.AddLinearKey(FFrameNumber(FMath::Max(StartTick + FadeInTicks, EndTick - FadeOutTicks)), 0.0f);
FadeChannel.AddLinearKey(FFrameNumber(EndTick), 1.0f);

Sequence.MarkPackageDirty();

FJsonObject Report;
Report.SetStringField("sequencePath", Sequence.GetPathName());
Report.SetNumberField("fadeInFrames", 36);
Report.SetNumberField("fadeOutFrames", 48);
Report.SetBoolField("fadeAudio", true);

UE_LOGFMT(LogAngelscript, Log, "Added cinematic fade-in (36f) and fade-out (48f) track to {}.", Sequence.GetPathName());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
