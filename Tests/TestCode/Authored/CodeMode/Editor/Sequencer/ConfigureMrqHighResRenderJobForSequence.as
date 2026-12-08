/**
 * @version v1
 * @summary Configures a Movie Render Queue UMoviePipelineQueue job for a generated LevelSequence with 4K EXR output, anti-aliasing samples, and warmup frames.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:Mutate
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:SequencerPipeline
 * @topic Cap:ClangAutoBind
 *
 * configure-mrq-high-res-render-job-for-sequence
 */
/**
 * @begin configure-mrq-high-res-render-job-for-sequence
 * @summary Allocates a UMoviePipelineExecutorJob on UMoviePipelineQueueSubsystem for LS_Master_Act01 with 3840x2160 EXR output and 8x8 temporal/spatial AA.
 * @topic CodeMode
 */
UMoviePipelineQueueSubsystem QueueSub = UMoviePipelineQueueSubsystem::Get();
if (QueueSub == nullptr || QueueSub.GetQueue() == nullptr)
{
	Throw("UMoviePipelineQueueSubsystem is unavailable in the current editor session.");
}

FSoftObjectPath SequencePath("/Game/Cinematics/Generated/LS_Master_Act01.LS_Master_Act01");
FSoftObjectPath MapPath("/Game/Maps/Cinematics/L_CinematicStage.L_CinematicStage");

UMoviePipelineQueue Queue = QueueSub.GetQueue();
Queue.Modify();

UMoviePipelineExecutorJob Job = Queue.AllocateNewJob(UMoviePipelineExecutorJob::StaticClass());
Job.JobName = "AI_MasterAct01_4K_EXR";
Job.Sequence = SequencePath;
Job.Map = MapPath;
Job.Author = "CodeModeAgent";

UMoviePipelinePrimaryConfig Config = Job.GetConfiguration();
Config.FindOrAddSettingByClass(UMoviePipelineDeferredPassBase::StaticClass());

UMoviePipelineImageSequenceOutput_EXR ExrOutput = Cast<UMoviePipelineImageSequenceOutput_EXR>(
	Config.FindOrAddSettingByClass(UMoviePipelineImageSequenceOutput_EXR::StaticClass())
);
ExrOutput.Compression = EEXRCompressionFormat::PIZ;
ExrOutput.bMultilayer = true;

UMoviePipelineOutputSetting OutputSetting = Cast<UMoviePipelineOutputSetting>(
	Config.FindOrAddSettingByClass(UMoviePipelineOutputSetting::StaticClass())
);
OutputSetting.OutputResolution = FIntPoint(3840, 2160);
OutputSetting.FileNameFormat = "{sequence_name}_{shot_name}_{frame_number}";
OutputSetting.bUseCustomFrameRate = true;
OutputSetting.OutputFrameRate = FFrameRate(24, 1);

UMoviePipelineAntiAliasingSetting AaSetting = Cast<UMoviePipelineAntiAliasingSetting>(
	Config.FindOrAddSettingByClass(UMoviePipelineAntiAliasingSetting::StaticClass())
);
AaSetting.SpatialSampleCount = 4;
AaSetting.TemporalSampleCount = 8;
AaSetting.bOverrideAntiAliasing = true;
AaSetting.EngineWarmUpCount = 32;
AaSetting.RenderWarmUpCount = 16;

UMoviePipelineConsoleVariableSetting CVarSetting = Cast<UMoviePipelineConsoleVariableSetting>(
	Config.FindOrAddSettingByClass(UMoviePipelineConsoleVariableSetting::StaticClass())
);
CVarSetting.ConsoleVariables.Add("r.RayTracing.Shadows", 1.0f);
CVarSetting.ConsoleVariables.Add("r.MotionBlurQuality", 4.0f);

FJsonObject Report;
Report.SetStringField("jobName", Job.JobName);
Report.SetStringField("sequence", SequencePath.ToString());
Report.SetStringField("map", MapPath.ToString());
Report.SetNumberField("width", 3840);
Report.SetNumberField("height", 2160);
Report.SetNumberField("spatialSamples", AaSetting.SpatialSampleCount);
Report.SetNumberField("temporalSamples", AaSetting.TemporalSampleCount);
Report.SetNumberField("engineWarmUpFrames", AaSetting.EngineWarmUpCount);

UE_LOGFMT(LogAngelscript, Log, "Configured MRQ job {} (3840x2160 EXR, 4x8 AA, 32 warmup frames) for {}.", Job.JobName, SequencePath.ToString());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
