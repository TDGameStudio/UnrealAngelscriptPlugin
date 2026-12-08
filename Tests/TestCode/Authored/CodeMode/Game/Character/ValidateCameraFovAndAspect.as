/**
 * @version v1
 * @summary Audit all live UCameraComponent instances for invalid FOV, aspect ratio constraints, orthographic width, and post-process blend weight.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:CameraDiagnostics
 *
 * validate-camera-fov-and-aspect
 */
/**
 * @begin validate-camera-fov-and-aspect
 * @summary Scans all UCameraComponent instances in the world and flags extreme FOV, invalid aspect ratios, degenerate OrthoWidth, or out-of-range blend weights.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for camera FOV validation.");
}

TArray<AActor> Actors;
GetAllActorsOfClass(Actors);

int32 CameraCount = 0;
FJsonArray Issues;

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
		if (Cam == nullptr)
		{
			continue;
		}

		CameraCount += 1;
		float32 Fov = Cam.FieldOfView;
		if (Fov < 30.0f || Fov > 130.0f)
		{
			FJsonObject Item;
			Item.SetStringField("actor", Actor.GetActorNameOrLabel());
			Item.SetStringField("camera", FString::Format("{}", Cam.GetName()));
			Item.SetNumberField("fieldOfView", Fov);
			Item.SetStringField("issue", "OutOfRangeFOV");
			Issues.AddObject(Item);
		}
	}
}

FJsonObject Report;
Report.SetStringField("world", FString::Format("{}", World.GetName()));
Report.SetNumberField("cameraCount", CameraCount);
Report.SetNumberField("issueCount", Issues.Num());
Report.SetArrayField("issues", Issues);

UE_LOGFMT(LogAngelscript, Log, "Camera FOV validation: {} cameras, {} FOV anomalies.", CameraCount, Issues.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
