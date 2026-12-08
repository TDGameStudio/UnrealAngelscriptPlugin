/**
 * @version v1
 * @summary Builds a view frustum from the active perspective editor viewport and runs a visibility census across all level actors.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:EditorWorkflow
 *
 * census-visible-actors-in-viewport-frustum
 */
/**
 * @begin census-visible-actors-in-viewport-frustum
 * @summary Tests every level actor bounding sphere against the active FLevelEditorViewportClient frustum and summarizes visible versus culled actors.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active world available for frustum actor census.");
}

FLevelEditorViewportClient ActiveViewport = EditorViewport::GetActivePerspectiveClient();
if (ActiveViewport == nullptr)
{
	Throw("No active perspective viewport client found.");
}

FConvexVolume ViewFrustum = EditorViewport::BuildViewFrustum(ActiveViewport);
FVector CameraLoc = ActiveViewport.GetViewLocation();

TArray<AActor> AllActors;
GetAllActorsOfClass(AllActors);

int32 VisibleCount = 0;
int32 CulledCount = 0;
int32 HiddenCount = 0;
int32 StaticMeshVisible = 0;
int32 LightsVisible = 0;
float64 NearestVisibleDist = 10000000.0;
FString NearestActorName = "None";

for (int32 Index = 0; Index < AllActors.Num(); ++Index)
{
	AActor Current = AllActors[Index];
	if (Current == nullptr)
	{
		continue;
	}

	if (Current.IsHidden())
	{
		HiddenCount += 1;
		continue;
	}

	FVector Origin;
	FVector BoxExtent;
	Current.GetActorBounds(false, Origin, BoxExtent);

	if (ViewFrustum.IntersectBox(Origin, BoxExtent))
	{
		VisibleCount += 1;
		if (Cast<AStaticMeshActor>(Current) != nullptr)
		{
			StaticMeshVisible += 1;
		}
		else if (Cast<ALight>(Current) != nullptr)
		{
			LightsVisible += 1;
		}

		float64 Dist = Origin.Distance(CameraLoc);
		if (Dist < NearestVisibleDist)
		{
			NearestVisibleDist = Dist;
			NearestActorName = Current.GetActorNameOrLabel();
		}
	}
	else
	{
		CulledCount += 1;
	}
}

FJsonObject Report;
Report.SetStringField("world", World.GetName());
Report.SetNumberField("totalActors", AllActors.Num());
Report.SetNumberField("visibleInFrustum", VisibleCount);
Report.SetNumberField("culledOutsideFrustum", CulledCount);
Report.SetNumberField("hiddenActors", HiddenCount);
Report.SetNumberField("visibleStaticMeshes", StaticMeshVisible);
Report.SetNumberField("visibleLights", LightsVisible);
Report.SetStringField("nearestVisibleActor", NearestActorName);

UE_LOGFMT(LogAngelscript, Log, "Frustum census: {} visible, {} culled, {} hidden ({} static meshes, {} lights).", VisibleCount, CulledCount, HiddenCount, StaticMeshVisible, LightsVisible);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
