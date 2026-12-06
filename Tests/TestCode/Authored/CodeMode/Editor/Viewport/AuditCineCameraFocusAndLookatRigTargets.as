/**
 * @version v1
 * @summary Audits CineCameraActor tracking focus and look-at rig targets to detect missing actors or invalid focus distances.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Cap:ActorScene
 *
 * audit-cine-camera-focus-and-lookat-rig-targets
 */
/**
 * @begin audit-cine-camera-focus-and-lookat-rig-targets
 * @summary Validates FocusSettings manual distances, TrackingFocusSettings actor references, and LookatTrackingSettings targets on all CineCameraActors.
 * @topic CodeMode
 */
TArray<ACineCameraActor> CineCameras;
GetAllActorsOfClass(CineCameras);

int32 BrokenFocusTargetCount = 0;
int32 BrokenLookatTargetCount = 0;
int32 InvalidManualFocusCount = 0;
FJsonArray RigIssues;

for (int32 Index = 0; Index < CineCameras.Num(); ++Index)
{
	ACineCameraActor Cam = CineCameras[Index];
	if (Cam == nullptr)
	{
		continue;
	}

	UCineCameraComponent Comp = Cam.GetCineCameraComponent();
	if (Comp == nullptr)
	{
		continue;
	}

	FJsonArray Warnings;
	ECameraFocusMethod FocusMethod = Comp.FocusSettings.FocusMethod;
	if (FocusMethod == ECameraFocusMethod::Manual)
	{
		float ManualDist = Comp.FocusSettings.ManualFocusDistance;
		if (ManualDist < 10.0f || ManualDist > 100000.0f)
		{
			InvalidManualFocusCount += 1;
			Warnings.AddString(f"ManualFocusDistance ({ManualDist} cm) is out of sensible [10, 100000] cm focus plane range.");
		}
	}
	else if (FocusMethod == ECameraFocusMethod::Tracking)
	{
		AActor FocusTarget = Comp.FocusSettings.TrackingFocusSettings.ActorToTrack.Get();
		if (FocusTarget == nullptr)
		{
			BrokenFocusTargetCount += 1;
			Warnings.AddString("Tracking focus enabled but TrackingFocusSettings.ActorToTrack is null or unresolved.");
		}
	}

	if (Cam.LookatTrackingSettings.bEnableLookAtTracking)
	{
		AActor LookatTarget = Cam.LookatTrackingSettings.ActorToTrack.Get();
		if (LookatTarget == nullptr)
		{
			BrokenLookatTargetCount += 1;
			Warnings.AddString("LookAt tracking enabled but LookatTrackingSettings.ActorToTrack is null.");
		}
	}

	if (Warnings.Num() > 0)
	{
		FJsonObject Entry;
		Entry.SetStringField("camera", Cam.GetActorNameOrLabel());
		Entry.SetBoolField("lookAtEnabled", Cam.LookatTrackingSettings.bEnableLookAtTracking);
		Entry.SetArrayField("warnings", Warnings);
		RigIssues.AddObject(Entry);
	}
}

if (RigIssues.Num() > 0)
{
	Warning(f"CineCamera focus/lookat audit flagged {RigIssues.Num()} cameras with broken targets or focus planes.");
}
else
{
	Log(f"All {CineCameras.Num()} CineCameraActors have valid focus and look-at target setups.");
}

FJsonObject Report;
Report.SetNumberField("cineCameraCount", CineCameras.Num());
Report.SetNumberField("brokenFocusTargetCount", BrokenFocusTargetCount);
Report.SetNumberField("brokenLookatTargetCount", BrokenLookatTargetCount);
Report.SetNumberField("invalidManualFocusCount", InvalidManualFocusCount);
Report.SetArrayField("rigIssues", RigIssues);

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
