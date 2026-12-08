/**
 * @version v1
 * @summary Binds an unbound PostProcessVolume into a LevelSequence and keyframes exposure compensation, bloom intensity, and vignette mood shifts.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorHybrid
 * @topic Access:Mutate
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:SequencerPipeline
 * @topic Cap:ClangAutoBind
 *
 * add-post-process-color-grading-track-to-sequence
 */
/**
 * @begin add-post-process-color-grading-track-to-sequence
 * @summary Finds the level's unbound APostProcessVolume, adds it to LS_AI_HeroDialogueIntro, and keys Settings.AutoExposureBias and VignetteIntensity across dramatic beats.
 * @topic CodeMode
 */
UWorld EditorWorld = GetCurrentWorld();
if (EditorWorld == nullptr)
{
	Throw("No active editor world is loaded.");
}

UEditorAssetSubsystem AssetSub = UEditorAssetSubsystem::Get();
ULevelSequence Sequence = Cast<ULevelSequence>(AssetSub.LoadAsset("/Game/Cinematics/Generated/LS_AI_HeroDialogueIntro"));
if (Sequence == nullptr || Sequence.GetMovieScene() == nullptr)
{
	Throw("LevelSequence /Game/Cinematics/Generated/LS_AI_HeroDialogueIntro was not found.");
}

TArray<APostProcessVolume> Volumes;
GetAllActorsOfClass(Volumes);
APostProcessVolume GlobalPPV = nullptr;
for (int32 Idx = 0; Idx < Volumes.Num(); ++Idx)
{
	if (Volumes[Idx] != nullptr && Volumes[Idx].bUnbound)
	{
		GlobalPPV = Volumes[Idx];
		break;
	}
}

if (GlobalPPV == nullptr)
{
	Throw("No unbound APostProcessVolume was found in the current level.");
}

UMovieScene MovieScene = Sequence.GetMovieScene();
MovieScene.Modify();

FGuid PpvGuid = MovieScene.AddPossessable(GlobalPPV.GetActorNameOrLabel(), GlobalPPV.GetClass());
Sequence.BindPossessableObject(PpvGuid, GlobalPPV, EditorWorld);

int32 TicksPerFrame = 1000;
TRange<FFrameNumber> FullRange(FFrameNumber(0), FFrameNumber(240 * TicksPerFrame));

// Exposure bias ramp for dark reveal beat
UMovieSceneFloatTrack ExposureTrack = MovieScene.AddTrack<UMovieSceneFloatTrack>(PpvGuid);
ExposureTrack.SetPropertyNameAndPath(FName("AutoExposureBias"), "Settings.AutoExposureBias");
UMovieSceneFloatSection ExposureSec = Cast<UMovieSceneFloatSection>(ExposureTrack.CreateNewSection());
ExposureSec.SetRange(FullRange);
ExposureTrack.AddSection(ExposureSec);

FMovieSceneFloatChannel ExpCh = ExposureSec.GetChannelProxy().GetChannel<FMovieSceneFloatChannel>(0);
ExpCh.AddCubicKey(FFrameNumber(0), 0.0f);
ExpCh.AddCubicKey(FFrameNumber(120 * TicksPerFrame), -1.25f);
ExpCh.AddCubicKey(FFrameNumber(220 * TicksPerFrame), 0.25f);

// Vignette intensification
UMovieSceneFloatTrack VignetteTrack = MovieScene.AddTrack<UMovieSceneFloatTrack>(PpvGuid);
VignetteTrack.SetPropertyNameAndPath(FName("VignetteIntensity"), "Settings.VignetteIntensity");
UMovieSceneFloatSection VignetteSec = Cast<UMovieSceneFloatSection>(VignetteTrack.CreateNewSection());
VignetteSec.SetRange(FullRange);
VignetteTrack.AddSection(VignetteSec);

FMovieSceneFloatChannel VigCh = VignetteSec.GetChannelProxy().GetChannel<FMovieSceneFloatChannel>(0);
VigCh.AddCubicKey(FFrameNumber(0), 0.35f);
VigCh.AddCubicKey(FFrameNumber(120 * TicksPerFrame), 0.85f);
VigCh.AddCubicKey(FFrameNumber(220 * TicksPerFrame), 0.40f);

// Bloom surge on climax
UMovieSceneFloatTrack BloomTrack = MovieScene.AddTrack<UMovieSceneFloatTrack>(PpvGuid);
BloomTrack.SetPropertyNameAndPath(FName("BloomIntensity"), "Settings.BloomIntensity");
UMovieSceneFloatSection BloomSec = Cast<UMovieSceneFloatSection>(BloomTrack.CreateNewSection());
BloomSec.SetRange(FullRange);
BloomTrack.AddSection(BloomSec);

FMovieSceneFloatChannel BloomCh = BloomSec.GetChannelProxy().GetChannel<FMovieSceneFloatChannel>(0);
BloomCh.AddCubicKey(FFrameNumber(0), 0.675f);
BloomCh.AddCubicKey(FFrameNumber(150 * TicksPerFrame), 1.85f);
BloomCh.AddCubicKey(FFrameNumber(220 * TicksPerFrame), 0.70f);

Sequence.MarkPackageDirty();

FJsonObject Report;
Report.SetStringField("sequencePath", Sequence.GetPathName());
Report.SetStringField("postProcessVolume", GlobalPPV.GetActorNameOrLabel());
Report.SetNumberField("animatedTrackCount", 3);

UE_LOGFMT(LogAngelscript, Log, "Bound {} and authored exposure, vignette, and bloom grading tracks in {}.", GlobalPPV.GetActorNameOrLabel(), Sequence.GetPathName());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
