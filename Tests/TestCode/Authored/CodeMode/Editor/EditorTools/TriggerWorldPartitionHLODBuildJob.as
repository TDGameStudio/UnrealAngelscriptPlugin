/**
 * @version v1
 * @summary Audits World Partition HLOD readiness on the active editor world and dispatches a programmatic BuildHLODs editor job when stale.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:WorldPartitionStreaming
 *
 * trigger-world-partition-hlod-build-job
 */
/**
 * @begin trigger-world-partition-hlod-build-job
 * @summary Verifies World Partition HLOD layer state via EditorBuildUtils and queues a BuildHLODs job if HLOD actors are outdated.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active editor world available for HLOD build check.");
}

FWorldPartitionHlodStatus HlodStatus;
bool bIsWorldPartition = EditorBuildUtils::GetWorldPartitionHlodStatus(World, HlodStatus);

bool bDispatchedHlodBuild = false;
if (bIsWorldPartition && HlodStatus.bHlodNeedsRebuild)
{
	bDispatchedHlodBuild = EditorBuildUtils::TriggerBuild(World, EEditorBuildType::BuildHLODs, false);
}

FJsonObject Report;
Report.SetStringField("worldName", World.GetName());
Report.SetBoolField("isWorldPartition", bIsWorldPartition);
Report.SetNumberField("hlodLayerCount", HlodStatus.HlodLayerCount);
Report.SetNumberField("hlodActorCount", HlodStatus.HlodActorCount);
Report.SetBoolField("hlodNeedsRebuild", HlodStatus.bHlodNeedsRebuild);
Report.SetBoolField("dispatchedBuildHLODs", bDispatchedHlodBuild);

UE_LOGFMT(LogAngelscript, Log, "World Partition HLOD status on '{}': wp={}, layers={}, needsRebuild={}, dispatched={}.", World.GetName(), bIsWorldPartition, HlodStatus.HlodLayerCount, HlodStatus.bHlodNeedsRebuild, bDispatchedHlodBuild);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
