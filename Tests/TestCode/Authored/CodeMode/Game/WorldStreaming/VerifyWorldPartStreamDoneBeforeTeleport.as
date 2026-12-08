/**
 * @version v1
 * @summary Verifies World Partition streaming completion at candidate teleporter destinations before permitting player warps.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:WorldPartitionStreaming
 *
 * verify-world-part-stream-done-before-teleport
 */
/**
 * @begin verify-world-part-stream-done-before-teleport
 * @summary Queries UWorldPartitionSubsystem streaming readiness at every TeleporterTarget actor location via WorldPartitionRuntimeDebug.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active runtime world available for pre-teleport streaming readiness check.");
}

TArray<AActor> TeleportTargets;
GetAllActorsOfClassWithTag(FName("TeleporterTarget"), TeleportTargets);

int32 ReadyCount = 0;
int32 NotReadyCount = 0;
FJsonArray UnreadyTargets;

for (int32 Idx = 0; Idx < TeleportTargets.Num(); ++Idx)
{
	AActor Target = TeleportTargets[Idx];
	if (Target == nullptr)
	{
		continue;
	}

	FVector DestLoc = Target.GetActorLocation();
	bool bStreamingReady = false;
	int32 PendingCells = 0;
	WorldPartitionRuntimeDebug::CheckLocationStreamingReady(World, DestLoc, bStreamingReady, PendingCells);

	if (bStreamingReady)
	{
		ReadyCount += 1;
	}
	else
	{
		NotReadyCount += 1;
		FJsonObject Item;
		Item.SetStringField("target", Target.GetActorNameOrLabel());
		Item.SetNumberField("destX", DestLoc.X);
		Item.SetNumberField("destY", DestLoc.Y);
		Item.SetNumberField("destZ", DestLoc.Z);
		Item.SetNumberField("pendingCells", PendingCells);
		UnreadyTargets.AddObject(Item);
	}
}

FJsonObject Report;
Report.SetNumberField("teleportTargetCount", TeleportTargets.Num());
Report.SetNumberField("streamingReadyCount", ReadyCount);
Report.SetNumberField("streamingNotReadyCount", NotReadyCount);
Report.SetArrayField("unreadyTargets", UnreadyTargets);

UE_LOGFMT(LogAngelscript, Log, "Pre-teleport streaming readiness: {} ready, {} unready out of {} destinations.", ReadyCount, NotReadyCount, TeleportTargets.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
