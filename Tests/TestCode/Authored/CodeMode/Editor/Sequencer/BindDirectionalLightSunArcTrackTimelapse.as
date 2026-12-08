/**
 * @version v1
 * @summary Binds the level's DirectionalLight into a timelapse LevelSequence and keyframes sun pitch arc and intensity from sunrise through noon to dusk.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorHybrid
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:SequencerPipeline
 * @topic Cap:ClangAutoBind
 *
 * bind-directional-light-sun-arc-track-for-timelapse
 */
/**
 * @begin bind-directional-light-sun-arc-track-for-timelapse
 * @summary Creates LS_AI_SunArcTimelapse, binds the first ADirectionalLight and its component, and keys pitch (-8 to -78 to -172 deg) plus intensity curves.
 * @topic CodeMode
 */
UWorld EditorWorld = GetCurrentWorld();
if (EditorWorld == nullptr)
{
	Throw("No active editor world is loaded.");
}

TArray<ADirectionalLight> SunLights;
GetAllActorsOfClass(SunLights);
if (SunLights.Num() == 0)
{
	Throw("No ADirectionalLight actor was found in the current level.");
}

ADirectionalLight SunActor = SunLights[0];
UDirectionalLightComponent SunComp = Cast<UDirectionalLightComponent>(SunActor.GetLightComponent());
if (SunComp == nullptr)
{
	Throw("DirectionalLight actor has no UDirectionalLightComponent.");
}

ULevelSequenceFactoryNew Factory = NewObject<ULevelSequenceFactoryNew>();
ULevelSequence Sequence = Cast<ULevelSequence>(
	UAssetToolsStatics::CreateAsset("LS_AI_SunArcTimelapse", "/Game/Cinematics/Generated", ULevelSequence::StaticClass(), Factory)
);
if (Sequence == nullptr || Sequence.GetMovieScene() == nullptr)
{
	Throw("Failed to create LS_AI_SunArcTimelapse.");
}

UMovieScene MovieScene = Sequence.GetMovieScene();
MovieScene.SetDisplayRate(FFrameRate(24, 1));
MovieScene.SetTickResolutionDirectly(FFrameRate(24000, 1));
int32 TotalFrames = 240;
int32 TicksPerFrame = 1000;
MovieScene.SetPlaybackRange(FFrameNumber(0), TotalFrames * TicksPerFrame);

FGuid SunGuid = MovieScene.AddPossessable(SunActor.GetActorNameOrLabel(), SunActor.GetClass());
Sequence.BindPossessableObject(SunGuid, SunActor, EditorWorld);

FGuid SunCompGuid = MovieScene.AddPossessable(SunComp.GetName(), SunComp.GetClass());
MovieScene.FindPossessable(SunCompGuid).SetParent(SunGuid);
Sequence.BindPossessableObject(SunCompGuid, SunComp, SunActor);

// Sun pitch rotation arc: sunrise -> noon -> dusk
UMovieScene3DTransformTrack RotTrack = MovieScene.AddTrack<UMovieScene3DTransformTrack>(SunGuid);
UMovieScene3DTransformSection RotSec = Cast<UMovieScene3DTransformSection>(RotTrack.CreateNewSection());
RotSec.SetRange(TRange<FFrameNumber>(FFrameNumber(0), FFrameNumber(TotalFrames * TicksPerFrame)));
RotTrack.AddSection(RotSec);

FMovieSceneDoubleChannel PitchCh = RotSec.GetChannelProxy().GetChannel<FMovieSceneDoubleChannel>(4);
PitchCh.AddCubicKey(FFrameNumber(0), -8.0);
PitchCh.AddCubicKey(FFrameNumber(120 * TicksPerFrame), -78.0);
PitchCh.AddCubicKey(FFrameNumber(240 * TicksPerFrame), -172.0);

// Sun intensity track: warm low sunrise -> bright noon -> dim dusk
UMovieSceneFloatTrack IntensityTrack = MovieScene.AddTrack<UMovieSceneFloatTrack>(SunCompGuid);
IntensityTrack.SetPropertyNameAndPath(FName("Intensity"), "Intensity");
UMovieSceneFloatSection IntensitySec = Cast<UMovieSceneFloatSection>(IntensityTrack.CreateNewSection());
IntensitySec.SetRange(TRange<FFrameNumber>(FFrameNumber(0), FFrameNumber(TotalFrames * TicksPerFrame)));
IntensityTrack.AddSection(IntensitySec);

FMovieSceneFloatChannel IntCh = IntensitySec.GetChannelProxy().GetChannel<FMovieSceneFloatChannel>(0);
IntCh.AddCubicKey(FFrameNumber(0), 2.5f);
IntCh.AddCubicKey(FFrameNumber(120 * TicksPerFrame), 10.5f);
IntCh.AddCubicKey(FFrameNumber(240 * TicksPerFrame), 1.8f);

Sequence.MarkPackageDirty();

FJsonObject Report;
Report.SetStringField("sequencePath", Sequence.GetPathName());
Report.SetStringField("sunLightActor", SunActor.GetActorNameOrLabel());
Report.SetNumberField("durationFrames", TotalFrames);
Report.SetNumberField("noonIntensityLux", 10.5);

UE_LOGFMT(LogAngelscript, Log, "Bound {} into timelapse sequence {} with sunrise-to-dusk sun arc.", SunActor.GetActorNameOrLabel(), Sequence.GetPathName());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
