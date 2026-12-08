/**
 * @version v1
 * @summary Inserts a UMovieSceneSlomoTrack on an action LevelSequence and keyframes a bullet-time speed ramp from 1.0x down to 0.15x and back.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:Mutate
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:SequencerPipeline
 * @topic Cap:ClangAutoBind
 *
 * add-time-dilation-slomo-ramp-track-to-action-shot
 */
/**
 * @begin add-time-dilation-slomo-ramp-track-to-action-shot
 * @summary Configures a cubic time-dilation ramp on LS_AI_ActionImpact across frames 40 to 136 so the impact beat plays at 15% speed.
 * @topic CodeMode
 */
UEditorAssetSubsystem AssetSub = UEditorAssetSubsystem::Get();
ULevelSequence Sequence = Cast<ULevelSequence>(AssetSub.LoadAsset("/Game/Cinematics/Generated/LS_AI_ActionImpact"));
if (Sequence == nullptr || Sequence.GetMovieScene() == nullptr)
{
	Throw("LevelSequence /Game/Cinematics/Generated/LS_AI_ActionImpact was not found.");
}

UMovieScene MovieScene = Sequence.GetMovieScene();
MovieScene.Modify();

UMovieSceneSlomoTrack SlomoTrack = MovieScene.FindTrack<UMovieSceneSlomoTrack>();
if (SlomoTrack == nullptr)
{
	SlomoTrack = MovieScene.AddTrack<UMovieSceneSlomoTrack>();
}
SlomoTrack.RemoveAllAnimationData();

int32 TicksPerFrame = 1000;
UMovieSceneSlomoSection SlomoSec = Cast<UMovieSceneSlomoSection>(SlomoTrack.CreateNewSection());
SlomoSec.SetRange(TRange<FFrameNumber>(FFrameNumber(0), FFrameNumber(180 * TicksPerFrame)));
SlomoTrack.AddSection(SlomoSec);

FMovieSceneFloatChannel DilationChannel = SlomoSec.GetChannelProxy().GetChannel<FMovieSceneFloatChannel>(0);
DilationChannel.AddCubicKey(FFrameNumber(40 * TicksPerFrame), 1.0f);
DilationChannel.AddCubicKey(FFrameNumber(56 * TicksPerFrame), 0.15f);
DilationChannel.AddCubicKey(FFrameNumber(116 * TicksPerFrame), 0.15f);
DilationChannel.AddCubicKey(FFrameNumber(136 * TicksPerFrame), 1.0f);

Sequence.MarkPackageDirty();

FJsonObject Report;
Report.SetStringField("sequencePath", Sequence.GetPathName());
Report.SetNumberField("rampInStartFrame", 40);
Report.SetNumberField("peakSlomoStartFrame", 56);
Report.SetNumberField("peakSlomoEndFrame", 116);
Report.SetNumberField("rampOutEndFrame", 136);
Report.SetNumberField("minTimeDilation", 0.15);

UE_LOGFMT(LogAngelscript, Log, "Keyframed bullet-time slomo ramp (1.0x -> 0.15x -> 1.0x) on {}.", Sequence.GetPathName());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
