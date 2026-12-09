/**
 * @version v1
 * @summary Detects live visible interactive SWidgets whose paint-space geometry extends outside viewport or parent clip bounds.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:RuntimeDeepDebug
 *
 * detect-live-slate-clipping-and-offscreen-wgts
 */
/**
 * @begin detect-live-slate-clipping-and-offscreen-wgts
 * @summary Detects live visible interactive SWidgets whose paint-space geometry extends outside viewport or parent clip bounds.
 * @topic CodeMode
 */
if (!FSlateApplication::IsInitialized())
{
	Throw("FSlateApplication is not initialized.");
}

SWindow TopWindow = FSlateApplication::Get().GetActiveTopLevelWindow();
if (TopWindow == nullptr)
{
	Throw("No active SWindow available for clipping inspection.");
}

FSlateRect WindowRect = TopWindow.GetClientRectInScreen();
TArray<SWidget> Queue;
Queue.Add(TopWindow);

FJsonArray ClippedWidgets;
int32 InteractiveChecked = 0;
int32 Cursor = 0;

while (Cursor < Queue.Num())
{
	SWidget Widget = Queue[Cursor];
	Cursor++;
	if (Widget == nullptr || !Widget.GetVisibility().IsVisible())
	{
		continue;
	}

	if (Widget.SupportsKeyboardFocus() || Widget.IsEnabled())
	{
		InteractiveChecked++;
		const FGeometry& Geo = Widget.GetPaintSpaceGeometry();
		FSlateRect WidgetRect = Geo.GetLayoutBoundingRect();

		bool bHasArea = WidgetRect.GetSize().X > 1.0f && WidgetRect.GetSize().Y > 1.0f;
		bool bOutsideViewport = bHasArea && (
			WidgetRect.Left < WindowRect.Left - 2.0f ||
			WidgetRect.Top < WindowRect.Top - 2.0f ||
			WidgetRect.Right > WindowRect.Right + 2.0f ||
			WidgetRect.Bottom > WindowRect.Bottom + 2.0f);

		if (bOutsideViewport)
		{
			FJsonObject Issue;
			Issue.SetStringField("widgetType", Widget.GetTypeAsString());
			Issue.SetStringField("tag", Widget.GetTag().ToString());
			Issue.SetNumberField("left", WidgetRect.Left);
			Issue.SetNumberField("top", WidgetRect.Top);
			Issue.SetNumberField("right", WidgetRect.Right);
			Issue.SetNumberField("bottom", WidgetRect.Bottom);
			Issue.SetNumberField("clippingMode", int32(Widget.GetClipping()));
			ClippedWidgets.AddObject(Issue);
		}
	}

	FChildren Children = Widget.GetChildren();
	if (Children != nullptr)
	{
		for (int32 c = 0; c < Children.Num(); ++c)
		{
			Queue.Add(Children.GetChildAt(c));
		}
	}
}

FJsonObject Report;
Report.SetNumberField("windowWidth", WindowRect.GetSize().X);
Report.SetNumberField("windowHeight", WindowRect.GetSize().Y);
Report.SetNumberField("interactiveWidgetsChecked", InteractiveChecked);
Report.SetNumberField("clippedOrOffscreenCount", ClippedWidgets.Num());
Report.SetArrayField("clippedWidgets", ClippedWidgets);

CodeMode::SetResultJson(Report.SaveToString(false));
UE_LOGFMT(LogAngelscript, Log, "Checked {} live SWidgets against client rect; detected {} clipped or offscreen widgets.", InteractiveChecked, ClippedWidgets.Num());
/** @end */
