/**
 * @version v1
 * @summary Probes FSlateApplication hit-test grid across viewport sample points to detect invisible click-blocking overlays.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:RuntimeDeepDebug
 *
 * inspect-slate-hit-test-grid-at-screen-coords
 */
/**
 * @begin inspect-slate-hit-test-grid-at-screen-coords
 * @summary Probes FSlateApplication hit-test grid across viewport sample points to detect invisible click-blocking overlays.
 * @topic CodeMode
 */
if (!FSlateApplication::IsInitialized())
{
	Throw("FSlateApplication is not initialized.");
}

FSlateApplication& SlateApp = FSlateApplication::Get();
SWindow TopWindow = SlateApp.GetActiveTopLevelWindow();
if (TopWindow == nullptr)
{
	Throw("No active SWindow found for hit-test probing.");
}

FSlateRect Bounds = TopWindow.GetClientRectInScreen();
TArray<FVector2D> NormalizedProbes;
NormalizedProbes.Add(FVector2D(0.1f, 0.1f));
NormalizedProbes.Add(FVector2D(0.5f, 0.5f));
NormalizedProbes.Add(FVector2D(0.9f, 0.1f));
NormalizedProbes.Add(FVector2D(0.1f, 0.9f));
NormalizedProbes.Add(FVector2D(0.9f, 0.9f));

FJsonArray ProbeResults;
int32 InvisibleBlockers = 0;

for (int32 i = 0; i < NormalizedProbes.Num(); ++i)
{
	FVector2D ScreenPos(
		Bounds.Left + Bounds.GetSize().X * NormalizedProbes[i].X,
		Bounds.Top + Bounds.GetSize().Y * NormalizedProbes[i].Y);

	FWidgetPath HitPath = SlateApp.LocateWindowUnderMouse(ScreenPos, SlateApp.GetInteractiveTopLevelWindows(), false, 0);
	FJsonObject Probe;
	Probe.SetNumberField("screenX", ScreenPos.X);
	Probe.SetNumberField("screenY", ScreenPos.Y);
	Probe.SetBoolField("validHitPath", HitPath.IsValid());

	if (HitPath.IsValid())
	{
		SWidget Leaf = HitPath.GetLastWidget();
		float32 Opacity = Leaf.GetRenderOpacity();
		bool bSuspiciousBlocker = Opacity <= 0.01f && Leaf.GetVisibility().IsHitTestVisible();
		if (bSuspiciousBlocker)
		{
			InvisibleBlockers++;
		}

		Probe.SetStringField("leafWidgetType", Leaf.GetTypeAsString());
		Probe.SetStringField("leafTag", Leaf.GetTag().ToString());
		Probe.SetNumberField("pathDepth", HitPath.Widgets.Num());
		Probe.SetNumberField("renderOpacity", Opacity);
		Probe.SetBoolField("invisibleHitBlocker", bSuspiciousBlocker);
	}

	ProbeResults.AddObject(Probe);
}

FJsonObject Report;
Report.SetNumberField("probeCount", NormalizedProbes.Num());
Report.SetNumberField("invisibleBlockerCount", InvisibleBlockers);
Report.SetArrayField("probes", ProbeResults);

CodeMode::SetResultJson(Report.SaveToString(false));
UE_LOGFMT(LogAngelscript, Log, "Probed Slate hit-test grid at {} viewport coordinates; detected {} invisible hit blockers.", NormalizedProbes.Num(), InvisibleBlockers);
/** @end */
