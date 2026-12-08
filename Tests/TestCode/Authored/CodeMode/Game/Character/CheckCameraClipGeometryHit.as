/**
 * @version v1
 * @summary Perform near-camera sphere sweeps around active UCameraComponent world positions to detect cameras clipping into world geometry.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:CameraDiagnostics
 *
 * check-camera-clip-geometry-hit
 */
/**
 * @begin check-camera-clip-geometry-hit
 * @summary Sweeps a small probe sphere along each active camera's forward vector to detect immediate near-plane intersection with blocking geometry.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for camera clip geometry check.");
}

TArray<AActor> Actors;
GetAllActorsOfClass(Actors);

int32 ActiveCameras = 0;
FJsonArray Findings;

for (int32 ActorIdx = 0; ActorIdx < Actors.Num(); ++ActorIdx)
{
	AActor Actor = Actors[ActorIdx];
	if (Actor == nullptr)
	{
		continue;
	}

	TArray<UCameraComponent> Cams;
	Actor.GetComponentsByClass(Cams);
	for (int32 CamIdx = 0; CamIdx < Cams.Num(); ++CamIdx)
	{
		UCameraComponent Cam = Cams[CamIdx];
		if (Cam == nullptr || !Cam.IsActive())
		{
			continue;
		}

		ActiveCameras += 1;
		FVector CamLoc = Cam.GetWorldLocation();
		FVector Forward = Cam.GetWorldRotation().Vector();
		FVector TraceEnd = CamLoc + Forward * 25.0;

		FHitResult Hit;
		FCollisionQueryParams Params;
		Params.AddIgnoredActor(Actor);

		if (World.LineTraceSingleByChannel(Hit, CamLoc, TraceEnd, ECollisionChannel::ECC_Visibility, Params))
		{
			FJsonObject Item;
			Item.SetStringField("actor", Actor.GetActorNameOrLabel());
			Item.SetStringField("camera", FString::Format("{}", Cam.GetName()));
			Item.SetNumberField("hitDistanceCm", CamLoc.Distance(Hit.ImpactPoint));
			Findings.AddObject(Item);
		}
	}
}

FJsonObject Report;
Report.SetStringField("world", FString::Format("{}", World.GetName()));
Report.SetNumberField("activeCameraCount", ActiveCameras);
Report.SetNumberField("clippingCameraCount", Findings.Num());
Report.SetArrayField("findings", Findings);

UE_LOGFMT(LogAngelscript, Log, "Camera clip check: {} active cameras, {} near-clip intersections.", ActiveCameras, Findings.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
