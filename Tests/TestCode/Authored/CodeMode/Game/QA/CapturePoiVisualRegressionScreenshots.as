/**
 * @version v1
 * @summary Stabilize fixed delta time, teleport the player view across VisualBaseline POIs, and trigger deterministic FScreenshotRequest visual regression captures.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:Mutate
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:VisualRegression
 *
 * capture-poi-visual-regression-screenshots
 */
/**
 * @begin capture-poi-visual-regression-screenshots
 * @summary Locks FApp fixed delta time, positions the camera across VisualBaseline markers, requests deterministic screenshots, and writes a manifest JSON.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for visual regression screenshot capture.");
}

TArray<APlayerController> Controllers;
GetAllActorsOfClass(Controllers);
if (Controllers.Num() == 0 || Controllers[0] == nullptr || Controllers[0].GetPawn() == nullptr)
{
	Throw("No local PlayerController with an active Pawn available for visual regression capture.");
}

APawn LocalPawn = Controllers[0].GetPawn();
FVector SavedLoc = LocalPawn.GetActorLocation();
FRotator SavedRot = LocalPawn.GetActorRotation();

bool bPrevFixedStep = FApp::UseFixedTimeStep();
double PrevFixedDelta = FApp::GetFixedDeltaTime();
FApp::SetUseFixedTimeStep(true);
FApp::SetFixedDeltaTime(1.0 / 60.0);

TArray<AActor> BaselinePois;
GetAllActorsOfClassWithTag(FName("VisualBaseline"), BaselinePois);

FJsonArray Captures;
FString OutputDir = FPaths::ProjectSavedDir() + "QAReports/VisualRegression/";

for (int32 Idx = 0; Idx < BaselinePois.Num(); ++Idx)
{
	AActor Poi = BaselinePois[Idx];
	if (Poi == nullptr)
	{
		continue;
	}

	LocalPawn.SetActorLocationAndRotation(Poi.GetActorLocation(), Poi.GetActorRotation(), false, true);
	Controllers[0].SetControlRotation(Poi.GetActorRotation());

	FString ShotName = OutputDir + World.GetName() + "_" + Poi.GetActorNameOrLabel() + ".png";
	FScreenshotRequest::RequestScreenshot(ShotName, false, false);

	FJsonObject Shot;
	Shot.SetStringField("poi", Poi.GetActorNameOrLabel());
	Shot.SetStringField("screenshotPath", ShotName);
	Shot.SetNumberField("x", Poi.GetActorLocation().X);
	Shot.SetNumberField("y", Poi.GetActorLocation().Y);
	Shot.SetNumberField("z", Poi.GetActorLocation().Z);
	Captures.AddObject(Shot);
}

LocalPawn.SetActorLocationAndRotation(SavedLoc, SavedRot, false, true);
FApp::SetUseFixedTimeStep(bPrevFixedStep);
FApp::SetFixedDeltaTime(PrevFixedDelta);

FJsonObject Report;
Report.SetStringField("world", World.GetName());
Report.SetNumberField("captureCount", Captures.Num());
Report.SetNumberField("fixedDeltaSeconds", 1.0 / 60.0);
Report.SetArrayField("captures", Captures);

FString ManifestPath = OutputDir + "VisualRegressionManifest.json";
FFileHelper::SaveStringToFile(Report.SaveToString(false), ManifestPath);
Report.SetStringField("manifestPath", ManifestPath);

UE_LOGFMT(LogAngelscript, Log, "Requested {} visual regression screenshots and wrote manifest to {}.", Captures.Num(), ManifestPath);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
