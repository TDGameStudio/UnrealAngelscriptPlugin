/**
 * @version v1
 * @summary Frames the selected actor with a low-distortion 35-degree telephoto FOV in Game View, queues a thumbnail preview capture, and restores viewport state.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorSceneLevel
 * @topic Access:Mutate
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:EditorWorkflow
 *
 * capture-asset-thumbnail-angle-preview
 */
/**
 * @begin capture-asset-thumbnail-angle-preview
 * @summary Computes tight bounding-sphere telephoto framing for the selected actor, queues FScreenshotRequest in Game View, and restores original camera settings.
 * @topic CodeMode
 */
UEditorActorSubsystem ActorSubsystem = UEditorActorSubsystem::Get();
if (ActorSubsystem == nullptr)
{
	Throw("UEditorActorSubsystem is unavailable.");
}

TArray<AActor> Selected = ActorSubsystem.GetSelectedLevelActors();
if (Selected.Num() == 0 || Selected[0] == nullptr)
{
	Throw("Select an actor to capture a thumbnail angle preview.");
}

FLevelEditorViewportClient ActiveViewport = EditorViewport::GetActivePerspectiveClient();
if (ActiveViewport == nullptr)
{
	Throw("No active perspective viewport client found.");
}

AActor TargetActor = Selected[0];
FVector Origin;
FVector Extent;
TargetActor.GetActorBounds(false, Origin, Extent);
float64 BoundingRadius = FMath::Max(Extent.Size(), 30.0);

FVector PrevLoc = ActiveViewport.GetViewLocation();
FRotator PrevRot = ActiveViewport.GetViewRotation();
float32 PrevFov = ActiveViewport.ViewFOV;
bool bPrevGameView = ActiveViewport.IsInGameView();

const float32 ThumbnailFov = 35.0f;
float64 HalfFovRad = FMath::DegreesToRadians(ThumbnailFov * 0.5f);
float64 Distance = (BoundingRadius / FMath::Sin(HalfFovRad)) * 1.15;

FVector CamDir = FVector(0.707, -0.707, 0.35).GetSafeNormal();
FVector ThumbCamLoc = Origin + CamDir * Distance;
FRotator ThumbCamRot = (Origin - ThumbCamLoc).Rotation();

ActiveViewport.ViewFOV = ThumbnailFov;
ActiveViewport.SetGameView(true);
ActiveViewport.SetViewLocation(ThumbCamLoc);
ActiveViewport.SetViewRotation(ThumbCamRot);
ActiveViewport.Invalidate();

FString OutputPath = FPaths::ProjectSavedDir() + "VisualQA/Thumbnails/" + TargetActor.GetActorNameOrLabel() + "_Thumb.png";
FScreenshotRequest::RequestScreenshot(OutputPath, false, false);

ActiveViewport.ViewFOV = PrevFov;
ActiveViewport.SetGameView(bPrevGameView);
ActiveViewport.SetViewLocation(PrevLoc);
ActiveViewport.SetViewRotation(PrevRot);
ActiveViewport.Invalidate();

FJsonObject Report;
Report.SetStringField("actor", TargetActor.GetActorNameOrLabel());
Report.SetNumberField("boundingRadiusCm", BoundingRadius);
Report.SetNumberField("cameraDistanceCm", Distance);
Report.SetNumberField("thumbnailFov", ThumbnailFov);
Report.SetStringField("outputPath", OutputPath);
Report.SetBoolField("viewportStateRestored", true);

UE_LOGFMT(LogAngelscript, Log, "Queued 35-degree thumbnail capture for {} at {} cm distance.", TargetActor.GetActorNameOrLabel(), Distance);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
