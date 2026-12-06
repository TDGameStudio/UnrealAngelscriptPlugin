/**
 * @version v1
 * @summary Audit APlayerCameraManager fade state, view pitch bounds, and active FOV overrides across all player controllers.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Cap:GameplayFramework
 *
 * audit-player-camera-manager-fade-and-shake-state
 */
/**
 * @begin audit-player-camera-manager-fade-and-shake-state
 * @summary Checks PlayerCameraManager for stuck black-screen fades, inverted ViewPitchMin/Max bounds, and extreme FOV values.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for PlayerCameraManager audit.");
}

TArray<APlayerController> Controllers;
GetAllActorsOfClass(Controllers);

FJsonArray Issues;
FJsonArray Managers;

for (int32 Index = 0; Index < Controllers.Num(); ++Index)
{
	APlayerController PC = Controllers[Index];
	if (PC == nullptr || PC.PlayerCameraManager == nullptr)
	{
		continue;
	}

	APlayerCameraManager CamMgr = PC.PlayerCameraManager;
	float64 Fov = CamMgr.GetFOVAngle();
	float64 FadeAmount = CamMgr.FadeAmount;
	bool bFading = CamMgr.bEnableFading;
	float64 PitchMin = CamMgr.ViewPitchMin;
	float64 PitchMax = CamMgr.ViewPitchMax;

	FJsonObject Entry;
	Entry.SetStringField("controller", PC.GetActorNameOrLabel());
	Entry.SetStringField("cameraManager", CamMgr.GetActorNameOrLabel());
	Entry.SetNumberField("fovAngle", Fov);
	Entry.SetBoolField("enableFading", bFading);
	Entry.SetNumberField("fadeAmount", FadeAmount);
	Entry.SetNumberField("viewPitchMin", PitchMin);
	Entry.SetNumberField("viewPitchMax", PitchMax);
	Managers.AddObject(Entry);

	if (bFading && FadeAmount >= 0.99)
	{
		FJsonObject Issue;
		Issue.SetStringField("controller", PC.GetActorNameOrLabel());
		Issue.SetStringField("issue", "CameraStuckAtFullScreenFade");
		Issue.SetNumberField("fadeAmount", FadeAmount);
		Issues.AddObject(Issue);
	}

	if (PitchMin >= PitchMax)
	{
		FJsonObject Issue;
		Issue.SetStringField("controller", PC.GetActorNameOrLabel());
		Issue.SetStringField("issue", "InvertedViewPitchBounds");
		Issue.SetNumberField("viewPitchMin", PitchMin);
		Issue.SetNumberField("viewPitchMax", PitchMax);
		Issues.AddObject(Issue);
	}

	if (Fov < 20.0 || Fov > 140.0)
	{
		FJsonObject Issue;
		Issue.SetStringField("controller", PC.GetActorNameOrLabel());
		Issue.SetStringField("issue", "ExtremeCameraManagerFOV");
		Issue.SetNumberField("fovAngle", Fov);
		Issues.AddObject(Issue);
	}
}

FJsonObject Report;
Report.SetStringField("world", World.GetName());
Report.SetNumberField("cameraManagerCount", Managers.Num());
Report.SetNumberField("issueCount", Issues.Num());
Report.SetArrayField("cameraManagers", Managers);
Report.SetArrayField("issues", Issues);

Log(f"PlayerCameraManager audit checked {Managers.Num()} managers ({Issues.Num()} issues).");
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
