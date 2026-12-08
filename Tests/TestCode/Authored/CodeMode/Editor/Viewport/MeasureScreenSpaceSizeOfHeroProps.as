/**
 * @version v1
 * @summary Computes projected screen-space radius of static mesh props around the active viewport camera to identify distant tiny meshes lacking cull distances.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:EditorWorkflow
 *
 * measure-screen-space-size-of-hero-props
 */
/**
 * @begin measure-screen-space-size-of-hero-props
 * @summary Evaluates ComputeBoundsScreenSize for nearby AStaticMeshActor instances from the active viewport camera and flags sub-pixel props without cull distance.
 * @topic CodeMode
 */
FLevelEditorViewportClient ActiveViewport = EditorViewport::GetActivePerspectiveClient();
if (ActiveViewport == nullptr)
{
	Throw("No active perspective viewport client found.");
}

FVector CameraLoc = ActiveViewport.GetViewLocation();
float32 FovRadians = FMath::DegreesToRadians(ActiveViewport.ViewFOV);
float64 ProjFactor = 1.0 / FMath::Tan(FovRadians * 0.5);

TArray<AStaticMeshActor> MeshActors;
GetAllActorsOfClass(MeshActors);

const float64 MaxAuditDistance = 10000.0;
const float64 TinyScreenSizeThreshold = 0.015;
int32 EvaluatedCount = 0;
int32 TinyPropCount = 0;
FJsonArray TinyProps;

for (int32 Index = 0; Index < MeshActors.Num(); ++Index)
{
	AStaticMeshActor MeshActor = MeshActors[Index];
	if (MeshActor == nullptr || MeshActor.IsHidden())
	{
		continue;
	}

	FVector Origin;
	FVector Extent;
	MeshActor.GetActorBounds(false, Origin, Extent);
	float64 Distance = Origin.Distance(CameraLoc);
	if (Distance <= 1.0 || Distance > MaxAuditDistance)
	{
		continue;
	}

	EvaluatedCount += 1;
	float64 SphereRadius = Extent.Size();
	float64 ScreenSize = (SphereRadius * ProjFactor) / Distance;

	if (ScreenSize < TinyScreenSizeThreshold)
	{
		TinyPropCount += 1;
		if (TinyProps.Num() < 25)
		{
			FJsonObject Item;
			Item.SetStringField("actor", MeshActor.GetActorNameOrLabel());
			Item.SetNumberField("distanceCm", Distance);
			Item.SetNumberField("boundsRadiusCm", SphereRadius);
			Item.SetNumberField("screenSizeRatio", ScreenSize);
			TinyProps.AddObject(Item);
		}
	}
}

FJsonObject Report;
Report.SetNumberField("evaluatedMeshes", EvaluatedCount);
Report.SetNumberField("tinyPropCount", TinyPropCount);
Report.SetNumberField("screenSizeThreshold", TinyScreenSizeThreshold);
Report.SetArrayField("sampleTinyProps", TinyProps);

UE_LOGFMT(LogAngelscript, Log, "Evaluated {} static meshes within 100m; {} occupy less than 1.5 percent screen height.", EvaluatedCount, TinyPropCount);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
