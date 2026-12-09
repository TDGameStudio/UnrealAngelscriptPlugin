/**
 * @version v1
 * @summary Audits live SWidget volatility flags inside active SInvalidationPanel subtrees that defeat Slate paint caching.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:RuntimeDeepDebug
 *
 * check-live-slate-volatility-and-invalidation
 */
/**
 * @begin check-live-slate-volatility-and-invalidation
 * @summary Audits live SWidget volatility flags inside active SInvalidationPanel subtrees that defeat Slate paint caching.
 * @topic CodeMode
 */
if (!FSlateApplication::IsInitialized())
{
	Throw("FSlateApplication is not initialized.");
}

SWindow ActiveWindow = FSlateApplication::Get().GetActiveTopLevelWindow();
if (ActiveWindow == nullptr)
{
	Throw("No active top-level SWindow available.");
}

TArray<SWidget> Queue;
TArray<bool> InsideInvalidation;
Queue.Add(ActiveWindow);
InsideInvalidation.Add(false);

FJsonArray VolatileCulprits;
int32 TotalSlateWidgets = 0;
int32 InvalidationPanelsFound = 0;
int32 Cursor = 0;

while (Cursor < Queue.Num())
{
	SWidget Widget = Queue[Cursor];
	bool bInInvalidationPanel = InsideInvalidation[Cursor];
	Cursor++;

	if (Widget == nullptr)
	{
		continue;
	}

	TotalSlateWidgets++;
	FString TypeName = Widget.GetTypeAsString();
	bool bIsInvalidationPanel = TypeName == "SInvalidationPanel";
	if (bIsInvalidationPanel)
	{
		InvalidationPanelsFound++;
	}

	bool bVolatileDirect = Widget.IsVolatile();
	bool bVolatileIndirect = Widget.IsVolatileIndirectly();
	if (bInInvalidationPanel && bVolatileDirect)
	{
		FJsonObject Entry;
		Entry.SetStringField("widgetType", TypeName);
		Entry.SetStringField("tag", Widget.GetTag().ToString());
		Entry.SetBoolField("isVolatileDirect", bVolatileDirect);
		Entry.SetBoolField("isVolatileIndirect", bVolatileIndirect);
		Entry.SetBoolField("isVisible", Widget.GetVisibility().IsVisible());
		VolatileCulprits.AddObject(Entry);
	}

	FChildren Children = Widget.GetChildren();
	if (Children != nullptr)
	{
		bool bChildInInvalidation = bInInvalidationPanel || bIsInvalidationPanel;
		for (int32 c = 0; c < Children.Num(); ++c)
		{
			Queue.Add(Children.GetChildAt(c));
			InsideInvalidation.Add(bChildInInvalidation);
		}
	}
}

FJsonObject Report;
Report.SetNumberField("totalSlateWidgets", TotalSlateWidgets);
Report.SetNumberField("invalidationPanelsFound", InvalidationPanelsFound);
Report.SetNumberField("volatileCulpritCount", VolatileCulprits.Num());
Report.SetArrayField("volatileCulprits", VolatileCulprits);

CodeMode::SetResultJson(Report.SaveToString(false));
UE_LOGFMT(LogAngelscript, Log, "Scanned {} live SWidgets across {} SInvalidationPanels; found {} volatile cache-busters.", TotalSlateWidgets, InvalidationPanelsFound, VolatileCulprits.Num());
/** @end */
