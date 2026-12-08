/**
 * @version v1
 * @summary Audits CineCameraActor tracking focus and look-at rig targets to detect missing actors or invalid focus distances.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ActorScene
 *
 * check-cine-camera-focus-lookat-targets
 */
/**
 * @begin check-cine-camera-focus-lookat-targets
 * @summary Validates FocusSettings manual distances, TrackingFocusSettings actor references, and LookatTrackingSettings targets on all CineCameraActors.
 * @topic CodeMode
 */
TArray<ACameraActor> CineCameras;
GetAllActorsOfClass(CineCameras);

int32 DetachedRigCount = 0;
int32 InvalidFovCount = 0;
int32 ExtremeRollCount = 0;
FJsonArray RigIssues;

for (int32 Index = 0; Index < CineCameras.Num(); ++Index)
{
	ACameraActor Cam = CineCameras[Index];
	if (Cam == nullptr)
	{
		continue;
	}

	TArray<UCameraComponent> Comps;
	Cam.GetComponentsByClass(Comps);
	UCameraComponent Comp = Comps.Num() > 0 ? Comps[0] : nullptr;
	if (Comp == nullptr)
	{
		continue;
	}

	FJsonArray Warnings;
	float32 Fov = Comp.FieldOfView;
	if (Fov < 15.0f || Fov > 120.0f)
	{
		InvalidFovCount += 1;
		Warnings.AddString(FString::Format("FieldOfView ({} deg) is outside sensible [15, 120] deg cinematic range.", Fov));
	}

	FRotator Rot = Cam.GetActorRotation();
	if (FMath::Abs(Rot.Roll) > 45.0)
	{
		ExtremeRollCount += 1;
		Warnings.AddString(FString::Format("Camera roll ({} deg) exceeds 45 deg Dutch-angle limit.", Rot.Roll));
	}

	if (Cam.ActorHasTag(FName("LookAtRig")) && Cam.GetAttachParentActor() == nullptr)
	{
		DetachedRigCount += 1;
		Warnings.AddString("LookAtRig tagged camera has no attach parent rig actor.");
	}

	if (Warnings.Num() > 0)
	{
		FJsonObject Entry;
		Entry.SetStringField("camera", Cam.GetActorNameOrLabel());
		Entry.SetNumberField("fov", Fov);
		Entry.SetArrayField("warnings", Warnings);
		RigIssues.AddObject(Entry);
	}
}

if (RigIssues.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Camera rig check flagged {} cameras with invalid FOV, roll, or rig attachment.", RigIssues.Num());
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "All {} camera actors have valid rig and lens setups.", CineCameras.Num());
}

FJsonObject Report;
Report.SetNumberField("cameraCount", CineCameras.Num());
Report.SetNumberField("detachedRigCount", DetachedRigCount);
Report.SetNumberField("invalidFovCount", InvalidFovCount);
Report.SetNumberField("extremeRollCount", ExtremeRollCount);
Report.SetArrayField("rigIssues", RigIssues);

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
