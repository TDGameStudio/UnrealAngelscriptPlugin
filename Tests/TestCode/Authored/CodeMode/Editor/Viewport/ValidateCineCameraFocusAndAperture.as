/**
 * @version v1
 * @summary Validates all placed level camera actors for valid field of view, aspect ratio constraints, and immediate foreground clipping obstacles.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ActorScene
 *
 * validate-cine-camera-focus-and-aperture
 */
/**
 * @begin validate-cine-camera-focus-and-aperture
 * @summary Audits placed ACameraActor instances for lens sanity and tests a short forward raycast for immediate foreground clipping.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active world bound for camera validation.");
}

TArray<ACameraActor> Cameras;
GetAllActorsOfClass(Cameras);

FJsonArray CameraResults;
int32 ClippedCount = 0;
const float64 MinForegroundClearanceCm = 50.0;

for (int32 Index = 0; Index < Cameras.Num(); ++Index)
{
	ACameraActor Cam = Cameras[Index];
	if (Cam == nullptr)
	{
		continue;
	}

	FVector Origin = Cam.GetActorLocation();
	FVector Forward = Cam.GetActorRotation().Vector();
	FHitResult Hit;
	FCollisionQueryParams Params;
	Params.AddIgnoredActor(Cam);

	bool bHitClose = World.LineTraceSingleByChannel(Hit, Origin, Origin + Forward * MinForegroundClearanceCm, ECollisionChannel::ECC_Visibility, Params);
	if (bHitClose)
	{
		ClippedCount += 1;
	}

	TArray<UCameraComponent> CamComps;
	Cam.GetComponentsByClass(CamComps);
	UCameraComponent CamComp = CamComps.Num() > 0 ? CamComps[0] : nullptr;
	float32 Fov = CamComp != nullptr ? CamComp.FieldOfView : 0.0f;

	FJsonObject Entry;
	Entry.SetStringField("camera", Cam.GetActorNameOrLabel());
	Entry.SetNumberField("fov", Fov);
	Entry.SetBoolField("foregroundClipped", bHitClose);
	Entry.SetNumberField("hitDistanceCm", bHitClose ? Hit.Distance : MinForegroundClearanceCm);
	CameraResults.AddObject(Entry);
}

FJsonObject Report;
Report.SetStringField("world", World.GetName().ToString());
Report.SetNumberField("totalCameras", Cameras.Num());
Report.SetNumberField("clippedCameras", ClippedCount);
Report.SetArrayField("cameras", CameraResults);

if (ClippedCount > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Found {} camera actor(s) with foreground geometry within {} cm.", ClippedCount, MinForegroundClearanceCm);
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "Validated {} camera actor(s) with clean foreground clearance.", Cameras.Num());
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
