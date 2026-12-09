/**
 * @version v1
 * @summary Profiles live SWindow widget tree nesting depth, SOverlay fan-out, and active SRetainerWidget render target count.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:RuntimeDeepDebug
 *
 * check-live-slate-paint-layer-and-z-order-depth
 */
/**
 * @begin check-live-slate-paint-layer-and-z-order-depth
 * @summary Profiles live SWindow widget tree nesting depth, SOverlay fan-out, and active SRetainerWidget render target count.
 * @topic CodeMode
 */
if (!FSlateApplication::IsInitialized())
{
	Throw("FSlateApplication is not initialized.");
}

SWindow TopWindow = FSlateApplication::Get().GetActiveTopLevelWindow();
if (TopWindow == nullptr)
{
	Throw("No active SWindow available for depth profiling.");
}

TArray<SWidget> Stack;
TArray<int32> Depths;
Stack.Add(TopWindow);
Depths.Add(0);

int32 MaxDepth = 0;
int32 TotalWidgets = 0;
int32 RetainerWidgets = 0;
int32 DeepBranchCount = 0;
int32 HighFanoutOverlays = 0;
FJsonArray DeepestPathSamples;

while (Stack.Num() > 0)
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

	TotalWidgets++;
	if (Depth > MaxDepth)
	{
		MaxDepth = Depth;
	}

	FString TypeName = Widget.GetTypeAsString();
	if (TypeName == "SRetainerWidget")
	{
		RetainerWidgets++;
	}

	FChildren Children = Widget.GetChildren();
	int32 ChildCount = Children != nullptr ? Children.Num() : 0;
	if (TypeName == "SOverlay" && ChildCount > 8)
	{
		HighFanoutOverlays++;
	}

	if (Depth >= 24 && DeepestPathSamples.Num() < 20)
	{
		DeepBranchCount++;
		FJsonObject Sample;
		Sample.SetStringField("type", TypeName);
		Sample.SetNumberField("depth", Depth);
		Sample.SetNumberField("childCount", ChildCount);
		DeepestPathSamples.AddObject(Sample);
	}

	if (Children != nullptr)
	{
		for (int32 c = 0; c < ChildCount; ++c)
		{
			Stack.Add(Children.GetChildAt(c));
			Depths.Add(Depth + 1);
		}
	}
}

FJsonObject Report;
Report.SetNumberField("totalSlateWidgets", TotalWidgets);
Report.SetNumberField("maxNestingDepth", MaxDepth);
Report.SetNumberField("activeRetainerWidgets", RetainerWidgets);
Report.SetNumberField("highFanoutOverlays", HighFanoutOverlays);
Report.SetNumberField("deepBranchCount", DeepBranchCount);
Report.SetArrayField("deepSamples", DeepestPathSamples);

CodeMode::SetResultJson(Report.SaveToString(false));
UE_LOGFMT(LogAngelscript, Log, "Profiled {} live SWidgets: maxDepth={}, retainers={}, heavyOverlays={}.", TotalWidgets, MaxDepth, RetainerWidgets, HighFanoutOverlays);
/** @end */
