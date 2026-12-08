/**
 * @version v1
 * @summary Enumerates all active level editor viewport panes, reporting viewport type, pixel dimensions, DPI scale, and keyboard focus state.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:EditorWorkflow
 *
 * inspect-active-viewport-layout-and-splitters
 */
/**
 * @begin inspect-active-viewport-layout-and-splitters
 * @summary Queries GEditor level viewport clients to inspect multi-pane viewport geometry, aspect ratios, and active focus ownership.
 * @topic CodeMode
 */
TArray<FLevelEditorViewportClient> Clients = EditorViewport::GetAllLevelViewportClients();
if (Clients.Num() == 0)
{
	Throw("No level editor viewports are currently open.");
}

FJsonArray Panes;
int32 PerspectiveCount = 0;
int32 OrthoCount = 0;
int32 ActivePaneIndex = -1;

for (int32 Index = 0; Index < Clients.Num(); ++Index)
{
	FLevelEditorViewportClient Client = Clients[Index];
	if (Client == nullptr)
	{
		continue;
	}

	bool bPerspective = Client.IsPerspective();
	if (bPerspective)
	{
		PerspectiveCount += 1;
	}
	else
	{
		OrthoCount += 1;
	}

	FIntPoint SizePx = Client.GetViewportSizeXY();
	float32 DpiScale = Client.GetDPIScale();
	bool bHasFocus = Client.IsFocused();
	if (bHasFocus)
	{
		ActivePaneIndex = Index;
	}

	FJsonObject Pane;
	Pane.SetNumberField("index", Index);
	Pane.SetStringField("type", Client.GetViewportTypeName());
	Pane.SetBoolField("isPerspective", bPerspective);
	Pane.SetNumberField("widthPx", SizePx.X);
	Pane.SetNumberField("heightPx", SizePx.Y);
	Pane.SetNumberField("dpiScale", DpiScale);
	Pane.SetBoolField("isFocused", bHasFocus);
	Pane.SetBoolField("isRealtime", Client.IsRealtime());
	Panes.AddObject(Pane);
}

FJsonObject Report;
Report.SetNumberField("totalPanes", Clients.Num());
Report.SetNumberField("perspectivePanes", PerspectiveCount);
Report.SetNumberField("orthoPanes", OrthoCount);
Report.SetNumberField("focusedPaneIndex", ActivePaneIndex);
Report.SetArrayField("panes", Panes);

UE_LOGFMT(LogAngelscript, Log, "Inspected {} viewport pane(s): {} perspective, {} orthographic.", Clients.Num(), PerspectiveCount, OrthoCount);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
