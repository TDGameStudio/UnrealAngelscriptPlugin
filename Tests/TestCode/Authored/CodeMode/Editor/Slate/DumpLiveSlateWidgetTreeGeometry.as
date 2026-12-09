/**
 * @version v1
 * @summary Traverses the live FSlateApplication SWindow hierarchy and dumps SWidget paint geometry, clipping, and opacity.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:RuntimeDeepDebug
 *
 * dump-live-slate-widget-tree-geometry
 */
/**
 * @begin dump-live-slate-widget-tree-geometry
 * @summary Traverses the live FSlateApplication SWindow hierarchy and dumps SWidget paint geometry, clipping, and opacity.
 * @topic CodeMode
 */
if (!FSlateApplication::IsInitialized())
{
	Throw("FSlateApplication is not initialized in this headless environment.");
}

FSlateApplication& SlateApp = FSlateApplication::Get();
SWindow ActiveWindow = SlateApp.GetActiveTopLevelWindow();
if (ActiveWindow == nullptr)
{
	Throw("No active top-level SWindow found in FSlateApplication.");
}

const int32 MaxDumpNodes = 250;
FJsonArray GeometryNodes;
TArray<SWidget> Stack;
TArray<int32> Depths;
Stack.Add(ActiveWindow);
Depths.Add(0);

int32 VisitedCount = 0;

while (Stack.Num() > 0 && GeometryNodes.Num() < MaxDumpNodes)
{
	int32 LastIdx = Stack.Num() - 1;
	SWidget Widget = Stack[LastIdx];
	int32 Depth = Depths[LastIdx];
	Stack.RemoveAt(LastIdx);
	Depths.RemoveAt(LastIdx);

	if (Widget == nullptr)
	{
		continue;
	}

	VisitedCount++;
	const FGeometry& Geo = Widget.GetPaintSpaceGeometry();
	FVector2D AbsPos = Geo.GetAbsolutePosition();
	FVector2D AbsSize = Geo.GetAbsoluteSize();

	FJsonObject Node;
	Node.SetStringField("type", Widget.GetTypeAsString());
	Node.SetStringField("tag", Widget.GetTag().ToString());
	Node.SetNumberField("depth", Depth);
	Node.SetNumberField("absX", AbsPos.X);
	Node.SetNumberField("absY", AbsPos.Y);
	Node.SetNumberField("width", AbsSize.X);
	Node.SetNumberField("height", AbsSize.Y);
	Node.SetNumberField("clippingMode", int32(Widget.GetClipping()));
	Node.SetNumberField("renderOpacity", Widget.GetRenderOpacity());
	Node.SetBoolField("isVisible", Widget.GetVisibility().IsVisible());
	GeometryNodes.AddObject(Node);

	FChildren Children = Widget.GetChildren();
	if (Children != nullptr)
	{
		for (int32 c = Children.Num() - 1; c >= 0; --c)
		{
			Stack.Add(Children.GetChildAt(c));
			Depths.Add(Depth + 1);
		}
	}
}

FJsonObject Report;
Report.SetStringField("windowTitle", ActiveWindow.GetTitle().ToString());
Report.SetNumberField("visitedSlateWidgets", VisitedCount);
Report.SetNumberField("dumpedNodeCount", GeometryNodes.Num());
Report.SetArrayField("nodes", GeometryNodes);

CodeMode::SetResultJson(Report.SaveToString(false));
UE_LOGFMT(LogAngelscript, Log, "Dumped {} live SWidget geometry entries from window '{}'.", GeometryNodes.Num(), ActiveWindow.GetTitle());
/** @end */
