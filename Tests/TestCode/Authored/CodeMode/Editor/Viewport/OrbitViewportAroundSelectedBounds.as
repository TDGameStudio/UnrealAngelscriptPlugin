/**
 * @version v1
 * @summary Computes an 8-point elevated camera orbit around currently selected level actors and tests each vantage point for line-of-sight occlusion.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorSceneLevel
 * @topic Access:Mutate
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:EditorWorkflow
 *
 * orbit-viewport-around-selected-bounds
 */
/**
 * @begin orbit-viewport-around-selected-bounds
 * @summary Calculates combined bounds of selected actors, evaluates 8 orbital viewport camera positions, and checks occlusion to the center.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available.");
}

UEditorActorSubsystem ActorSubsystem = UEditorActorSubsystem::Get();
if (ActorSubsystem == nullptr)
{
	Throw("UEditorActorSubsystem is not available.");
}

TArray<AActor> Selected = ActorSubsystem.GetSelectedLevelActors();
if (Selected.Num() == 0)
{
	Throw("Select at least one level actor before computing an orbital camera ring.");
}

FVector SumCenter = FVector::ZeroVector;
for (int32 Index = 0; Index < Selected.Num(); ++Index)
{
	if (Selected[Index] != nullptr)
	{
		SumCenter += Selected[Index].GetActorLocation();
	}
}
FVector OrbitCenter = SumCenter / float64(Selected.Num());

const int32 NumAngles = 8;
const float64 OrbitRadius = 600.0;
const float64 OrbitHeight = 260.0;
int32 UnobstructedCount = 0;
FJsonArray VantagePoints;

for (int32 Step = 0; Step < NumAngles; ++Step)
{
	float64 AngleDeg = float64(Step) * (360.0 / float64(NumAngles));
	float64 AngleRad = FMath::DegreesToRadians(AngleDeg);
	FVector CamPos = OrbitCenter + FVector(FMath::Cos(AngleRad) * OrbitRadius, FMath::Sin(AngleRad) * OrbitRadius, OrbitHeight);

	FHitResult Hit;
	FCollisionQueryParams Params;
	for (int32 SelIdx = 0; SelIdx < Selected.Num(); ++SelIdx)
	{
		if (Selected[SelIdx] != nullptr)
		{
			Params.AddIgnoredActor(Selected[SelIdx]);
		}
	}

	bool bBlocked = World.LineTraceSingleByChannel(Hit, CamPos, OrbitCenter, ECollisionChannel::ECC_Visibility, Params);
	if (!bBlocked)
	{
		UnobstructedCount += 1;
	}

	FJsonObject Point;
	Point.SetNumberField("azimuthDeg", AngleDeg);
	Point.SetNumberField("x", CamPos.X);
	Point.SetNumberField("y", CamPos.Y);
	Point.SetNumberField("z", CamPos.Z);
	Point.SetBoolField("occluded", bBlocked);
	VantagePoints.AddObject(Point);
}

FLevelEditorViewportClient ActiveViewport = EditorViewport::GetActivePerspectiveClient();
if (ActiveViewport != nullptr)
{
	FVector FirstPos = OrbitCenter + FVector(OrbitRadius, 0.0, OrbitHeight);
	ActiveViewport.SetViewLocation(FirstPos);
	ActiveViewport.SetViewRotation((OrbitCenter - FirstPos).Rotation());
	ActiveViewport.Invalidate();
}

FJsonObject Report;
Report.SetNumberField("selectedActorCount", Selected.Num());
Report.SetNumberField("orbitAnglesEvaluated", NumAngles);
Report.SetNumberField("unobstructedAngles", UnobstructedCount);
Report.SetArrayField("vantagePoints", VantagePoints);

UE_LOGFMT(LogAngelscript, Log, "Evaluated {} orbital camera positions around {} selected actor(s); {} unobstructed.", NumAngles, Selected.Num(), UnobstructedCount);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
