/**
 * @version v1
 * @summary Tests whether the active perspective editor viewport camera is currently clipped inside solid world geometry or an enclosed volume.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:EditorWorkflow
 *
 * detect-viewport-camera-inside-geometry
 */
/**
 * @begin detect-viewport-camera-inside-geometry
 * @summary Probes the active FLevelEditorViewportClient camera position with sphere overlaps and six-axis traces to detect solid geometry clipping.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active world available for camera clipping check.");
}

FLevelEditorViewportClient ActiveViewport = EditorViewport::GetActivePerspectiveClient();
if (ActiveViewport == nullptr)
{
	Throw("No active perspective viewport client found.");
}

FVector CameraLoc = ActiveViewport.GetViewLocation();
TArray<FOverlapResult> Overlaps;
FCollisionQueryParams QueryParams;
bool bOverlapped = System::OverlapMultiByChannel(Overlaps, CameraLoc, FQuat::Identity, ECollisionChannel::ECC_WorldStatic, FCollisionShape::MakeSphere(12.0f), QueryParams);

FJsonArray OverlappingActors;
for (int32 Index = 0; Index < Overlaps.Num(); ++Index)
{
	AActor HitActor = Overlaps[Index].GetActor();
	if (HitActor != nullptr)
	{
		OverlappingActors.AddString(HitActor.GetActorNameOrLabel());
	}
}

TArray<FVector> ProbeDirs;
ProbeDirs.Add(FVector(1.0, 0.0, 0.0));
ProbeDirs.Add(FVector(-1.0, 0.0, 0.0));
ProbeDirs.Add(FVector(0.0, 1.0, 0.0));
ProbeDirs.Add(FVector(0.0, -1.0, 0.0));
ProbeDirs.Add(FVector(0.0, 0.0, 1.0));
ProbeDirs.Add(FVector(0.0, 0.0, -1.0));

int32 EnclosedDirections = 0;
for (int32 DirIdx = 0; DirIdx < ProbeDirs.Num(); ++DirIdx)
{
	FHitResult Hit;
	if (System::LineTraceSingleByChannel(Hit, CameraLoc, CameraLoc + ProbeDirs[DirIdx] * 150.0, ECollisionChannel::ECC_Visibility, QueryParams))
	{
		EnclosedDirections += 1;
	}
}

bool bLikelyClipped = bOverlapped || EnclosedDirections == 6;

FJsonObject Report;
Report.SetStringField("world", World.GetName());
Report.SetNumberField("cameraX", CameraLoc.X);
Report.SetNumberField("cameraY", CameraLoc.Y);
Report.SetNumberField("cameraZ", CameraLoc.Z);
Report.SetBoolField("sphereOverlapDetected", bOverlapped);
Report.SetNumberField("enclosedAxesCount", EnclosedDirections);
Report.SetBoolField("likelyClippedInsideGeometry", bLikelyClipped);
Report.SetArrayField("overlappingActors", OverlappingActors);

if (bLikelyClipped)
{
	Warning(f"Active viewport camera appears clipped inside geometry (overlaps={Overlaps.Num()}, enclosedAxes={EnclosedDirections}).");
}
else
{
	Log(f"Active viewport camera is clear of solid geometry (enclosedAxes={EnclosedDirections}/6).");
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
