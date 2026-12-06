/**
 * @version v1
 * @summary Detect actors with multiple simultaneously active UCameraComponents or ViewTarget actors with zero active cameras.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Cap:CameraDiagnostics
 *
 * audit-active-camera-duplicate-activation
 */
/**
 * @begin audit-active-camera-duplicate-activation
 * @summary Scans all actors carrying UCameraComponent instances and flags ambiguous multi-active camera setups or inactive ViewTarget cameras.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for active camera duplication audit.");
}

TArray<APlayerController> Controllers;
GetAllActorsOfClass(Controllers);

TArray<AActor> ViewTargets;
for (int32 CtrlIdx = 0; CtrlIdx < Controllers.Num(); ++CtrlIdx)
{
	if (Controllers[CtrlIdx] != nullptr && Controllers[CtrlIdx].GetViewTarget() != nullptr)
	{
		ViewTargets.AddUnique(Controllers[CtrlIdx].GetViewTarget());
	}
}

TArray<AActor> Actors;
GetAllActorsOfClass(Actors);

FJsonArray Issues;
int32 ActorsWithCameras = 0;

for (int32 ActorIdx = 0; ActorIdx < Actors.Num(); ++ActorIdx)
{
	AActor Owner = Actors[ActorIdx];
	if (Owner == nullptr)
	{
		continue;
	}

	TArray<UCameraComponent> Cameras;
	Owner.GetComponentsByClass(Cameras);
	if (Cameras.Num() == 0)
	{
		continue;
	}

	ActorsWithCameras += 1;
	int32 ActiveCount = 0;
	for (int32 CamIdx = 0; CamIdx < Cameras.Num(); ++CamIdx)
	{
		if (Cameras[CamIdx] != nullptr && Cameras[CamIdx].IsActive())
		{
			ActiveCount += 1;
		}
	}

	if (ActiveCount > 1)
	{
		FJsonObject Item;
		Item.SetStringField("actor", Owner.GetActorNameOrLabel());
		Item.SetNumberField("totalCameras", Cameras.Num());
		Item.SetNumberField("activeCameras", ActiveCount);
		Item.SetStringField("issue", "MultipleActiveCamerasOnSingleActor");
		Issues.AddObject(Item);
	}
	else if (ActiveCount == 0 && ViewTargets.Contains(Owner))
	{
		FJsonObject Item;
		Item.SetStringField("actor", Owner.GetActorNameOrLabel());
		Item.SetNumberField("totalCameras", Cameras.Num());
		Item.SetStringField("issue", "ViewTargetActorHasZeroActiveCameras");
		Issues.AddObject(Item);
	}
}

FJsonObject Report;
Report.SetStringField("world", World.GetName());
Report.SetNumberField("actorsWithCameras", ActorsWithCameras);
Report.SetNumberField("viewTargetCount", ViewTargets.Num());
Report.SetNumberField("issueCount", Issues.Num());
Report.SetArrayField("issues", Issues);

Log(f"Active camera duplication audit inspected {ActorsWithCameras} camera-owning actors ({Issues.Num()} issues).");
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
