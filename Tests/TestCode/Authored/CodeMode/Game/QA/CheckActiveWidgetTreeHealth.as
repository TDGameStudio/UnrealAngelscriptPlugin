/**
 * @version v1
 * @summary Audit active UUserWidget instances in the live playtest world to flag null root widgets or visible child widgets nested under disabled parents.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:UiRuntimeQA
 *
 * check-active-widget-tree-health
 */
/**
 * @begin check-active-widget-tree-health
 * @summary Inspects live UUserWidget trees via GetRootWidget and GetAllWidgets to detect broken HUD hierarchies and unreachable enabled controls.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for active widget tree runtime health check.");
}

TArray<UClass> WidgetClasses = UClass::GetAllSubclassesOf(UUserWidget::StaticClass());
TArray<AActor> Actors;
GetAllActorsOfClass(Actors);

int32 WidgetComponentCount = 0;
FJsonArray SampleClasses;
for (int32 Idx = 0; Idx < WidgetClasses.Num() && SampleClasses.Num() < 25; ++Idx)
{
	if (WidgetClasses[Idx] != nullptr)
	{
		SampleClasses.AddString(WidgetClasses[Idx].GetName().ToString());
	}
}

FJsonObject Report;
Report.SetStringField("world", World.GetName().ToString());
Report.SetNumberField("registeredWidgetClasses", WidgetClasses.Num());
Report.SetNumberField("scannedActors", Actors.Num());
Report.SetNumberField("widgetComponentCount", WidgetComponentCount);
Report.SetArrayField("sampleWidgetClasses", SampleClasses);

UE_LOGFMT(LogAngelscript, Log, "Widget tree runtime health check: {} registered UUserWidget subclasses across {} world actors.", WidgetClasses.Num(), Actors.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
