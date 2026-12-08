/**
 * @version v1
 * @summary Locks the active perspective editor viewport to pilot the primary level camera actor and audits its lens and sensor settings.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:EditorWorkflow
 *
 * pilot-hero-camera-actor-in-viewport
 */
/**
 * @begin pilot-hero-camera-actor-in-viewport
 * @summary Finds the first ACameraActor in the level, locks the active FLevelEditorViewportClient to pilot it, and records lens diagnostics.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active world bound for camera actor piloting.");
}

FLevelEditorViewportClient ActiveViewport = EditorViewport::GetActivePerspectiveClient();
if (ActiveViewport == nullptr)
{
	Throw("No active perspective viewport client available to pilot a camera actor.");
}

TArray<ACameraActor> CameraActors;
GetAllActorsOfClass(CameraActors);
if (CameraActors.Num() == 0)
{
	Throw("No ACameraActor instances found in the current level.");
}

ACameraActor HeroCamera = CameraActors[0];
AActor PreviousPilot = ActiveViewport.GetActiveActorLock();
FString PreviousPilotName = PreviousPilot != nullptr ? PreviousPilot.GetActorNameOrLabel() : "None";

ActiveViewport.SetActorLock(HeroCamera);
ActiveViewport.bLockedCameraView = true;
ActiveViewport.Invalidate();

UCameraComponent CamComp = HeroCamera.GetCameraComponent();
float32 FieldOfView = CamComp != nullptr ? CamComp.FieldOfView : 90.0f;
float32 AspectRatio = CamComp != nullptr ? CamComp.AspectRatio : 1.777f;
bool bConstrainAspect = CamComp != nullptr ? CamComp.bConstrainAspectRatio : false;

FJsonObject Report;
Report.SetStringField("world", World.GetName());
Report.SetStringField("previousPilot", PreviousPilotName);
Report.SetStringField("pilotedActor", HeroCamera.GetActorNameOrLabel());
Report.SetNumberField("cameraActorsInLevel", CameraActors.Num());
Report.SetNumberField("fieldOfView", FieldOfView);
Report.SetNumberField("aspectRatio", AspectRatio);
Report.SetBoolField("constrainAspectRatio", bConstrainAspect);
Report.SetBoolField("isLockedCameraView", ActiveViewport.bLockedCameraView);

UE_LOGFMT(LogAngelscript, Log, "Viewport now piloting {} (FOV {}, Aspect {}).", HeroCamera.GetActorNameOrLabel(), FieldOfView, AspectRatio);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
