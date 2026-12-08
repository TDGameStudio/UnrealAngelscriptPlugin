/**
 * @version v1
 * @summary Deprojects the viewport center and rule-of-thirds focal points into world rays and reports the hit actors and distances along each ray.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:EditorWorkflow
 *
 * deproject-viewport-center-ray-target
 */
/**
 * @begin deproject-viewport-center-ray-target
 * @summary Converts five normalized screen coordinates on the active viewport into world-space rays via FSceneView::DeprojectFVector2D and raycasts into the scene.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available.");
}

FLevelEditorViewportClient ActiveViewport = EditorViewport::GetActivePerspectiveClient();
if (ActiveViewport == nullptr)
{
	Throw("No active perspective viewport client available for screen-to-world deprojection.");
}

FIntPoint SizePx = ActiveViewport.GetViewportSizeXY();
TArray<FVector2D> SampleUVs;
SampleUVs.Add(FVector2D(0.5, 0.5));
SampleUVs.Add(FVector2D(0.333, 0.333));
SampleUVs.Add(FVector2D(0.666, 0.333));
SampleUVs.Add(FVector2D(0.333, 0.666));
SampleUVs.Add(FVector2D(0.666, 0.666));

const float64 TraceDistance = 50000.0;
int32 HitCount = 0;
FJsonArray Samples;

for (int32 Index = 0; Index < SampleUVs.Num(); ++Index)
{
	FVector2D PixelPos(SampleUVs[Index].X * float64(SizePx.X), SampleUVs[Index].Y * float64(SizePx.Y));
	FVector WorldOrigin;
	FVector WorldDirection;
	bool bDeprojected = EditorViewport::DeprojectPixelToWorld(ActiveViewport, PixelPos, WorldOrigin, WorldDirection);

	FHitResult Hit;
	FCollisionQueryParams Params;
	bool bHit = bDeprojected && World.LineTraceSingleByChannel(Hit, WorldOrigin, WorldOrigin + WorldDirection * TraceDistance, ECollisionChannel::ECC_Visibility, Params);
	if (bHit)
	{
		HitCount += 1;
	}

	FJsonObject Sample;
	Sample.SetNumberField("uvX", SampleUVs[Index].X);
	Sample.SetNumberField("uvY", SampleUVs[Index].Y);
	Sample.SetBoolField("hit", bHit);
	Sample.SetStringField("actor", (bHit && Hit.GetActor() != nullptr) ? Hit.GetActor().GetActorNameOrLabel() : "SkyOrVoid");
	Sample.SetNumberField("distanceCm", bHit ? Hit.Distance : TraceDistance);
	Samples.AddObject(Sample);
}

FJsonObject Report;
Report.SetNumberField("viewportWidth", SizePx.X);
Report.SetNumberField("viewportHeight", SizePx.Y);
Report.SetNumberField("raysCast", SampleUVs.Num());
Report.SetNumberField("raysHit", HitCount);
Report.SetArrayField("samples", Samples);

UE_LOGFMT(LogAngelscript, Log, "Deprojected {} composition rays from viewport; {} hit scene geometry.", SampleUVs.Num(), HitCount);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
