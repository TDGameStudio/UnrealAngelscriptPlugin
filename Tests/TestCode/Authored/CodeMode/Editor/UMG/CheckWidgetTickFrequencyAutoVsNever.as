/**
 * @version v1
 * @summary Audit UWidgetBlueprint assets for EWidgetTickFrequency::Auto on widgets that neither implement Event Tick nor require ticking.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:UMGTreeInspect
 * @topic Cap:BPGraph
 *
 * check-widget-tick-frequency-auto-vs-never
 */
/**
 * @begin check-widget-tick-frequency-auto-vs-never
 * @summary Inspects UWidgetBlueprint TickFrequency settings alongside Blueprint graph Tick events to flag widgets that can switch to Never.
 * @topic CodeMode
 */
TArray<FAssetData> Assets;
IAssetRegistry::GetAssetsByPath(FName("/Game/UI"), Assets, true);

FJsonObject Report;
FJsonArray CandidatesForNever;
int32 ScannedBlueprints = 0;
int32 AutoTickCount = 0;
int32 NeverTickCount = 0;

for (int32 Idx = 0; Idx < Assets.Num(); ++Idx)
{
	UWidgetBlueprint WidgetBP = Cast<UWidgetBlueprint>(Assets[Idx].GetAsset());
	if (WidgetBP == nullptr)
	{
		continue;
	}

	ScannedBlueprints += 1;
	EWidgetTickFrequency Freq = WidgetBP.TickFrequency;
	if (Freq == EWidgetTickFrequency::Never)
	{
		NeverTickCount += 1;
		continue;
	}

	AutoTickCount += 1;
	bool bHasTickNode = BlueprintAudit::HasEventNode(WidgetBP, FName("Tick"));
	bool bHasActiveAnimations = WidgetBP.Animations.Num() > 0;
	bool bHasBindings = UMGAudit::GetPropertyBindings(WidgetBP).Num() > 0;

	if (!bHasTickNode && !bHasActiveAnimations && !bHasBindings)
	{
		FJsonObject Candidate;
		Candidate.SetStringField("assetPath", Assets[Idx].PackageName.ToString());
		Candidate.SetStringField("tickFrequency", "Auto");
		Candidate.SetBoolField("hasTickNode", false);
		Candidate.SetBoolField("hasAnimations", false);
		Candidate.SetBoolField("hasBindings", false);
		CandidatesForNever.AddObject(Candidate);
	}
}

Report.SetNumberField("scannedWidgetBlueprints", ScannedBlueprints);
Report.SetNumberField("autoTickCount", AutoTickCount);
Report.SetNumberField("neverTickCount", NeverTickCount);
Report.SetNumberField("neverTickCandidateCount", CandidatesForNever.Num());
Report.SetArrayField("neverTickCandidates", CandidatesForNever);

UE_LOGFMT(LogAngelscript, Log, "Audited {} WidgetBlueprints ({} Auto, {} Never, {} safe to set Never).", ScannedBlueprints, AutoTickCount, NeverTickCount, CandidatesForNever.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
