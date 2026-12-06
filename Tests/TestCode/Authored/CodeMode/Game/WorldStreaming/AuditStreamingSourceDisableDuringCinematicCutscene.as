/**
 * @version v1
 * @summary Audits active cinematic camera actors far from player pawns to verify World Partition streaming source coverage during cutscenes.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Cap:WorldPartitionStreaming
 *
 * audit-streaming-source-disable-during-cinematic-cutscene
 */
/**
 * @begin audit-streaming-source-disable-during-cinematic-cutscene
 * @summary Checks ACameraActor view targets displaced far from the player pawn for an enabled UWorldPartitionStreamingSourceComponent.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active runtime world available for cinematic streaming source audit.");
}

const float64 RemoteCutsceneDistCm = 15000.0;
TArray<APlayerController> Controllers;
GetAllActorsOfClass(Controllers);

int32 InspectedControllers = 0;
int32 RemoteCamerasWithoutSource = 0;
FJsonArray Findings;

for (int32 Idx = 0; Idx < Controllers.Num(); ++Idx)
{
	APlayerController Pc = Controllers[Idx];
	if (Pc == nullptr)
	{
		continue;
	}

	InspectedControllers += 1;
	AActor ViewTarget = Pc.GetViewTarget();
	APawn Pawn = Pc.GetControlledPawn();
	if (ViewTarget == nullptr || Pawn == nullptr || ViewTarget == Pawn)
	{
		continue;
	}

	float64 SeparationCm = (ViewTarget.GetActorLocation() - Pawn.GetActorLocation()).Size();
	if (SeparationCm < RemoteCutsceneDistCm)
	{
		continue;
	}

	TArray<UWorldPartitionStreamingSourceComponent> Sources;
	ViewTarget.GetComponentsByClass(Sources);

	bool bHasEnabledSource = false;
	for (int32 SrcIdx = 0; SrcIdx < Sources.Num(); ++SrcIdx)
	{
		if (Sources[SrcIdx] != nullptr && Sources[SrcIdx].IsStreamingEnabled())
		{
			bHasEnabledSource = true;
			break;
		}
	}

	if (!bHasEnabledSource)
	{
		RemoteCamerasWithoutSource += 1;
		FJsonObject Item;
		Item.SetStringField("controller", Pc.GetActorNameOrLabel());
		Item.SetStringField("viewTarget", ViewTarget.GetActorNameOrLabel());
		Item.SetStringField("viewTargetClass", f"{ViewTarget.GetClass().GetName()}");
		Item.SetNumberField("distanceFromPawnCm", SeparationCm);
		Findings.AddObject(Item);
	}
}

FJsonObject Report;
Report.SetNumberField("inspectedControllers", InspectedControllers);
Report.SetNumberField("remoteCutsceneThresholdCm", RemoteCutsceneDistCm);
Report.SetNumberField("remoteCamerasWithoutSource", RemoteCamerasWithoutSource);
Report.SetArrayField("findings", Findings);

Log(f"Cinematic streaming source audit: {RemoteCamerasWithoutSource} remote camera view targets lack an active streaming source.");
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
