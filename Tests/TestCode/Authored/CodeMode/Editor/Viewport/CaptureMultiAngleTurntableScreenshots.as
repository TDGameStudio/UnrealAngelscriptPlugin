/**
 * @version v1
 * @summary Captures deterministic front, side, back, and three-quarter turntable screenshots around the selected hero actor and writes a visual QA manifest.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorSceneLevel
 * @topic Access:Mutate
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:EditorWorkflow
 *
 * capture-multi-angle-turntable-screenshots
 */
/**
 * @begin capture-multi-angle-turntable-screenshots
 * @summary Orbits the active FLevelEditorViewportClient around the selected actor, queues FScreenshotRequest captures per angle, and saves a JSON manifest.
 * @topic CodeMode
 */
UEditorActorSubsystem ActorSubsystem = UEditorActorSubsystem::Get();
if (ActorSubsystem == nullptr)
{
	Throw("UEditorActorSubsystem is required for turntable capture.");
}

TArray<AActor> Selected = ActorSubsystem.GetSelectedLevelActors();
if (Selected.Num() == 0 || Selected[0] == nullptr)
{
	Throw("Select a hero actor before capturing turntable screenshots.");
}

FLevelEditorViewportClient ActiveViewport = EditorViewport::GetActivePerspectiveClient();
if (ActiveViewport == nullptr)
{
	Throw("No active perspective viewport client available.");
}

AActor HeroActor = Selected[0];
FVector Origin;
FVector Extent;
HeroActor.GetActorBounds(false, Origin, Extent);
float64 Radius = FMath::Max(Extent.Size() * 2.4, 250.0);

FVector InitialLoc = ActiveViewport.GetViewLocation();
FRotator InitialRot = ActiveViewport.GetViewRotation();

TArray<FString> AngleLabels;
AngleLabels.Add("Front");
AngleLabels.Add("Right");
AngleLabels.Add("Back");
AngleLabels.Add("ThreeQuarter");

TArray<float64> AzimuthsDeg;
AzimuthsDeg.Add(0.0);
AzimuthsDeg.Add(90.0);
AzimuthsDeg.Add(180.0);
AzimuthsDeg.Add(45.0);

FString OutputDir = FPaths::ProjectSavedDir() + "VisualQA/Turntable/" + HeroActor.GetActorNameOrLabel() + "/";
FJsonArray Captures;

for (int32 Index = 0; Index < AngleLabels.Num(); ++Index)
{
	float64 Rad = FMath::DegreesToRadians(AzimuthsDeg[Index]);
	FVector CamLoc = Origin + FVector(FMath::Cos(Rad) * Radius, FMath::Sin(Rad) * Radius, Radius * 0.35);
	FRotator CamRot = (Origin - CamLoc).Rotation();

	ActiveViewport.SetViewLocation(CamLoc);
	ActiveViewport.SetViewRotation(CamRot);
	ActiveViewport.Invalidate();

	FString ShotPath = OutputDir + AngleLabels[Index] + ".png";
	FScreenshotRequest::RequestScreenshot(ShotPath, false, false);

	FJsonObject Shot;
	Shot.SetStringField("angle", AngleLabels[Index]);
	Shot.SetNumberField("azimuthDeg", AzimuthsDeg[Index]);
	Shot.SetStringField("filePath", ShotPath);
	Captures.AddObject(Shot);
}

ActiveViewport.SetViewLocation(InitialLoc);
ActiveViewport.SetViewRotation(InitialRot);
ActiveViewport.Invalidate();

FJsonObject Manifest;
Manifest.SetStringField("actor", HeroActor.GetActorNameOrLabel());
Manifest.SetNumberField("orbitRadiusCm", Radius);
Manifest.SetArrayField("captures", Captures);

FString ManifestPath = OutputDir + "manifest.json";
FFileHelper::SaveStringToFile(Manifest.SaveToString(false), ManifestPath);

UE_LOGFMT(LogAngelscript, Log, "Queued {} turntable screenshots for {} and saved manifest to {}.", AngleLabels.Num(), HeroActor.GetActorNameOrLabel(), ManifestPath);
CodeMode::SetResultJson(Manifest.SaveToString(false));
/** @end */
