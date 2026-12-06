/**
 * @version v1
 * @summary Perform near-camera sphere sweeps around active UCameraComponent world positions to detect cameras clipping into world geometry.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Cap:CameraDiagnostics
 *
 * audit-camera-clip-plane-and-geometry-intersection
 */
/**
 * @begin audit-camera-clip-plane-and-geometry-intersection
 * @summary Sweeps a small probe sphere along each active camera's forward vector to detect immediate near-plane intersection with blocking geometry.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for camera clip-plane intersection audit.");
}

TArray<AActor> Actors;
GetAllActorsOfClass(Actors);

FJsonArray ClippedCameras;
int32 ActiveCameraCount = 0;

for (int32 ActorIdx = 0; ActorIdx < Actors.Num(); ++ActorIdx)
{
	AActor Owner = Actors[ActorIdx];
	if (Owner == nullptr)
	{
		continue;
	}

	TArray<UCameraComponent> Cameras;
	Owner.GetComponentsByClass(Cameras);

	for (int32 CamIdx = 0; CamIdx < Cameras.Num(); ++CamIdx)
	{
		UCameraComponent Cam = Cameras[CamIdx];
		if (Cam == nullptr || !Cam.IsActive())
		{
			continue;
		}

		ActiveCameraCount += 1;
		FVector CamLoc = Cam.GetWorldLocation();
		FVector Forward = Cam.GetForwardVector();
		FVector EndLoc = CamLoc + Forward * 12.0;

		TArray<AActor> IgnoreActors;
		FHitResult Hit;
		bool bBlocked = System::SphereTraceSingle(
			CamLoc,
			EndLoc,
			8.0,
			ETraceTypeQuery::Camera,
			false,
			IgnoreActors,
			EDrawDebugTrace::None,
			Hit,
			true
		);

		if (bBlocked && (Hit.bStartPenetrating || Hit.Distance < 6.0))
		{
			FJsonObject Item;
			Item.SetStringField("owner", Owner.GetActorNameOrLabel());
			Item.SetStringField("camera", Cam.GetName());
			Item.SetBoolField("startPenetrating", Hit.bStartPenetrating);
			Item.SetNumberField("hitDistanceCm", Hit.Distance);
			Item.SetStringField("blockingActor", Hit.GetActor() != nullptr ? Hit.GetActor().GetActorNameOrLabel() : "None");
			ClippedCameras.AddObject(Item);
			Warning(f"Camera {Owner.GetActorNameOrLabel()}.{Cam.GetName()} intersecting near geometry.");
		}
	}
}

FJsonObject Report;
Report.SetStringField("world", World.GetName());
Report.SetNumberField("activeCameraCount", ActiveCameraCount);
Report.SetNumberField("clippedCount", ClippedCameras.Num());
Report.SetArrayField("clippedCameras", ClippedCameras);

Log(f"Camera near-plane clip audit checked {ActiveCameraCount} active cameras ({ClippedCameras.Num()} clipped).");
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
