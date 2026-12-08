/**
 * @version v1
 * @summary Adds a UMovieSceneMaterialParameterCollectionTrack to a LevelSequence and keyframes global wetness and emissive pulse parameters across the shot.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:Mutate
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:SequencerPipeline
 * @topic Cap:ClangAutoBind
 *
 * animate-material-parameter-collection-track-in-sequence
 */
/**
 * @begin animate-material-parameter-collection-track-in-sequence
 * @summary Attaches MPC_GlobalWeather to LS_AI_HeroDialogueIntro via a MaterialParameterCollection track and keys RainWetness and RuneEmissivePulse curves.
 * @topic CodeMode
 */
UEditorAssetSubsystem AssetSub = UEditorAssetSubsystem::Get();
ULevelSequence Sequence = Cast<ULevelSequence>(AssetSub.LoadAsset("/Game/Cinematics/Generated/LS_AI_HeroDialogueIntro"));
UMaterialParameterCollection WeatherMpc = Cast<UMaterialParameterCollection>(
	AssetSub.LoadAsset("/Game/Materials/Collections/MPC_GlobalWeather")
);

if (Sequence == nullptr || Sequence.GetMovieScene() == nullptr)
{
	Throw("LevelSequence /Game/Cinematics/Generated/LS_AI_HeroDialogueIntro was not found.");
}
if (WeatherMpc == nullptr)
{
	Throw("MaterialParameterCollection /Game/Materials/Collections/MPC_GlobalWeather was not found.");
}

UMovieScene MovieScene = Sequence.GetMovieScene();
MovieScene.Modify();

UMovieSceneMaterialParameterCollectionTrack MpcTrack = MovieScene.AddTrack<UMovieSceneMaterialParameterCollectionTrack>();
MpcTrack.MPC = WeatherMpc;

int32 TicksPerFrame = 1000;
UMovieSceneParameterSection ParamSec = Cast<UMovieSceneParameterSection>(MpcTrack.CreateNewSection());
ParamSec.SetRange(TRange<FFrameNumber>(FFrameNumber(0), FFrameNumber(240 * TicksPerFrame)));
MpcTrack.AddSection(ParamSec);

// Animate RainWetness from dry (0.0) to storm-drenched (0.95)
ParamSec.AddScalarParameterKey(FName("RainWetness"), FFrameNumber(0), 0.0f);
ParamSec.AddScalarParameterKey(FName("RainWetness"), FFrameNumber(120 * TicksPerFrame), 0.55f);
ParamSec.AddScalarParameterKey(FName("RainWetness"), FFrameNumber(240 * TicksPerFrame), 0.95f);

// Animate RuneEmissivePulse spike on dialogue climax
ParamSec.AddScalarParameterKey(FName("RuneEmissivePulse"), FFrameNumber(0), 0.2f);
ParamSec.AddScalarParameterKey(FName("RuneEmissivePulse"), FFrameNumber(156 * TicksPerFrame), 4.5f);
ParamSec.AddScalarParameterKey(FName("RuneEmissivePulse"), FFrameNumber(216 * TicksPerFrame), 0.4f);

Sequence.MarkPackageDirty();

FJsonObject Report;
Report.SetStringField("sequencePath", Sequence.GetPathName());
Report.SetStringField("mpcAsset", WeatherMpc.GetPathName());
Report.SetNumberField("animatedScalarParameters", 2);
Report.SetNumberField("totalKeysAdded", 6);

UE_LOGFMT(LogAngelscript, Log, "Animated MPC {} scalar curves (RainWetness, RuneEmissivePulse) in {}.", WeatherMpc.GetName(), Sequence.GetPathName());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
