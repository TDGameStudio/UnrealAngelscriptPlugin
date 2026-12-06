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

Log(f"World Partition HLOD status on '{World.GetName()}': wp={bIsWorldPartition}, layers={HlodStatus.HlodLayerCount}, needsRebuild={HlodStatus.bHlodNeedsRebuild}, dispatched={bDispatchedHlodBuild}.");
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
