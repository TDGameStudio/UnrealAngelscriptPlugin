/**
 * @version v1
 * @summary Audit all live UCameraComponent instances for invalid FOV, aspect ratio constraints, orthographic width, and post-process blend weight.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Cap:CameraDiagnostics
 *
 * audit-camera-fov-aspect-and-projection-sanity
 */
/**
 * @begin audit-camera-fov-aspect-and-projection-sanity
 * @summary Scans all UCameraComponent instances in the world and flags extreme FOV, invalid aspect ratios, degenerate OrthoWidth, or out-of-range blend weights.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for camera projection sanity audit.");
}

TArray<AActor> Actors;
GetAllActorsOfClass(Actors);

FJsonArray Violations;
int32 CameraCount = 0;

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
		if (Cam == nullptr)
		{
			continue;
		}

		CameraCount += 1;
		float64 Fov = Cam.FieldOfView;
		float64 Aspect = Cam.AspectRatio;
		float64 PPWeight = Cam.PostProcessBlendWeight;

		if (Cam.ProjectionMode == ECameraProjectionMode::Perspective && (Fov < 25.0 || Fov > 135.0))
		{
			FJsonObject Item;
			Item.SetStringField("owner", Owner.GetActorNameOrLabel());
			Item.SetStringField("camera", Cam.GetName());
			Item.SetStringField("issue", "PerspectiveFieldOfViewOutOfSafeRange");
			Item.SetNumberField("fieldOfView", Fov);
			Violations.AddObject(Item);
		}

		if (Cam.ProjectionMode == ECameraProjectionMode::Orthographic && Cam.OrthoWidth <= 1.0)
		{
			FJsonObject Item;
			Item.SetStringField("owner", Owner.GetActorNameOrLabel());
			Item.SetStringField("camera", Cam.GetName());
			Item.SetStringField("issue", "OrthographicCameraWithDegenerateWidth");
			Item.SetNumberField("orthoWidth", Cam.OrthoWidth);
			Violations.AddObject(Item);
		}

		if (Cam.bConstrainAspectRatio && (Aspect < 0.5 || Aspect > 4.0))
		{
			FJsonObject Item;
			Item.SetStringField("owner", Owner.GetActorNameOrLabel());
			Item.SetStringField("camera", Cam.GetName());
			Item.SetStringField("issue", "ConstrainedAspectRatioOutOfBounds");
			Item.SetNumberField("aspectRatio", Aspect);
			Violations.AddObject(Item);
		}

		if (PPWeight < 0.0 || PPWeight > 1.0)
		{
			FJsonObject Item;
			Item.SetStringField("owner", Owner.GetActorNameOrLabel());
			Item.SetStringField("camera", Cam.GetName());
			Item.SetStringField("issue", "PostProcessBlendWeightOutOfUnitRange");
			Item.SetNumberField("postProcessBlendWeight", PPWeight);
			Violations.AddObject(Item);
		}
	}
}

FJsonObject Report;
Report.SetStringField("world", World.GetName());
Report.SetNumberField("cameraCount", CameraCount);
Report.SetNumberField("violationCount", Violations.Num());
Report.SetArrayField("violations", Violations);

Log(f"Camera projection audit scanned {CameraCount} cameras ({Violations.Num()} violations).");
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
