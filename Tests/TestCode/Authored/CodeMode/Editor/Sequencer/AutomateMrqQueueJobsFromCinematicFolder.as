/**
 * @version v1
 * @summary Populates a Movie Render Queue batch from all shot LevelSequences using UMoviePipelineQueueSubsystem.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:SequencerPipeline
 * @topic Cap:ClangAutoBind
 *
 * automate-mrq-queue-jobs-from-cinematic-folder
 */
/**
 * @begin automate-mrq-queue-jobs-from-cinematic-folder
 * @summary Allocates MRQ executor jobs for every LevelSequence under /Game/Cinematics/Shots with a shared preset config and map.
 * @topic CodeMode
 */
UMoviePipelineQueueSubsystem MrqSubsystem = UMoviePipelineQueueSubsystem::Get();
if (MrqSubsystem == nullptr)
{
	Throw("UMoviePipelineQueueSubsystem is unavailable.");
}

UMoviePipelineQueue Queue = MrqSubsystem.GetQueue();
if (Queue == nullptr)
{
	Throw("Active Movie Render Queue is unavailable.");
}

UMoviePipelinePrimaryConfig PresetConfig = Cast<UMoviePipelinePrimaryConfig>(
	UEditorAssetSubsystem::Get().LoadAsset("/Game/Cinematics/MRQPresets/MRQ_HighQualityEXR"));
FSoftObjectPath RenderMapPath("/Game/Maps/Cinematics_Master.Cinematics_Master");

Queue.DeleteAllJobs();

TArray<FAssetData> ShotAssets;
IAssetRegistry::GetAssetsByPath(FName("/Game/Cinematics/Shots"), ShotAssets, true);

FJsonArray QueuedJobs;
for (int32 Index = 0; Index < ShotAssets.Num(); ++Index)
{
	ULevelSequence ShotSeq = Cast<ULevelSequence>(ShotAssets[Index].GetAsset());
	if (ShotSeq == nullptr)
	{
		continue;
	}

	UMoviePipelineExecutorJob Job = Queue.AllocateNewJob(UMoviePipelineExecutorJob::StaticClass());
	if (Job == nullptr)
	{
		continue;
	}

	Job.JobName = ShotSeq.GetName();
	Job.Sequence = FSoftObjectPath(ShotSeq.GetPathName());
	Job.Map = RenderMapPath;
	if (PresetConfig != nullptr)
	{
		Job.SetPresetOrigin(PresetConfig);
	}

	FJsonObject Entry;
	Entry.SetStringField("jobName", Job.JobName);
	Entry.SetStringField("sequence", ShotSeq.GetPathName());
	Entry.SetStringField("map", RenderMapPath.ToString());
	Entry.SetBoolField("presetApplied", PresetConfig != nullptr);
	QueuedJobs.AddObject(Entry);
}

FJsonObject Report;
Report.SetNumberField("queuedJobCount", QueuedJobs.Num());
Report.SetBoolField("hasPresetConfig", PresetConfig != nullptr);
Report.SetArrayField("jobs", QueuedJobs);

UE_LOGFMT(LogAngelscript, Log, "Populated Movie Render Queue with {} shot jobs from /Game/Cinematics/Shots.", QueuedJobs.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
