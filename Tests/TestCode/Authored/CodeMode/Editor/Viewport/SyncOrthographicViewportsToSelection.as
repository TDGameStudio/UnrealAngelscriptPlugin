/**
 * @version v1
 * @summary Synchronizes all open orthographic editor viewports to focus on the current selection centroid with unified zoom scale.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorSceneLevel
 * @topic Access:Mutate
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:EditorWorkflow
 *
 * sync-orthographic-viewports-to-selection
 */
/**
 * @begin sync-orthographic-viewports-to-selection
 * @summary Centers every orthographic FLevelEditorViewportClient onto the selected actors centroid and harmonizes their OrthoZoom values.
 * @topic CodeMode
 */
UEditorActorSubsystem ActorSubsystem = UEditorActorSubsystem::Get();
if (ActorSubsystem == nullptr)
{
	Throw("UEditorActorSubsystem is unavailable.");
}

TArray<AActor> Selected = ActorSubsystem.GetSelectedLevelActors();
if (Selected.Num() == 0)
{
	Throw("Select at least one actor to synchronize orthographic viewports.");
}

FVector Centroid = FVector::ZeroVector;
for (int32 Index = 0; Index < Selected.Num(); ++Index)
{
	if (Selected[Index] != nullptr)
	{
		Centroid += Selected[Index].GetActorLocation();
	}
}
Centroid /= float64(Selected.Num());

TArray<FLevelEditorViewportClient> Clients = EditorViewport::GetAllLevelViewportClients();
const float32 TargetOrthoZoom = 2500.0f;
int32 SyncedOrthoCount = 0;
FJsonArray SyncedViews;

for (int32 Index = 0; Index < Clients.Num(); ++Index)
{
	FLevelEditorViewportClient Client = Clients[Index];
	if (Client == nullptr || Client.IsPerspective())
	{
		continue;
	}

	Client.SetViewLocation(Centroid);
	Client.SetOrthoZoom(TargetOrthoZoom);
	Client.Invalidate();
	SyncedOrthoCount += 1;

	FJsonObject ViewEntry;
	ViewEntry.SetNumberField("viewportIndex", Index);
	ViewEntry.SetStringField("viewportType", Client.GetViewportTypeName());
	ViewEntry.SetNumberField("orthoZoom", TargetOrthoZoom);
	SyncedViews.AddObject(ViewEntry);
}

FJsonObject Report;
Report.SetNumberField("selectedActors", Selected.Num());
Report.SetNumberField("syncedOrthoViewports", SyncedOrthoCount);
Report.SetNumberField("centroidX", Centroid.X);
Report.SetNumberField("centroidY", Centroid.Y);
Report.SetNumberField("centroidZ", Centroid.Z);
Report.SetArrayField("viewports", SyncedViews);

UE_LOGFMT(LogAngelscript, Log, "Synchronized {} orthographic viewport(s) to selection centroid.", SyncedOrthoCount);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
