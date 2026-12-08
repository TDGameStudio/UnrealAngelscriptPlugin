/**
 * @version v1
 * @summary Detect per-frame Tick-polling FDelegateEditorBinding property bindings in UWidgetBlueprint assets under /Game/UI.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:UMGTreeInspect
 *
 * detect-per-frame-property-bindings-tick-polling
 */
/**
 * @begin detect-per-frame-property-bindings-tick-polling
 * @summary Scans UWidgetBlueprint::Bindings for FDelegateEditorBinding entries that poll properties every Slate Tick instead of using event-driven updates.
 * @topic CodeMode
 */
TArray<FAssetData> Assets;
IAssetRegistry::GetAssetsByPath(FName("/Game/UI"), Assets, true);

FJsonObject Report;
FJsonArray TickBindings;
int32 ScannedBlueprints = 0;
int32 HighRiskFunctionBindings = 0;
int32 PropertyPathBindings = 0;

for (int32 Idx = 0; Idx < Assets.Num(); ++Idx)
{
	UWidgetBlueprint WidgetBP = Cast<UWidgetBlueprint>(Assets[Idx].GetAsset());
	if (WidgetBP == nullptr)
	{
		continue;
	}

	ScannedBlueprints += 1;
	TArray<FDelegateEditorBinding> Bindings = UMGAudit::GetPropertyBindings(WidgetBP);
	for (int32 BIdx = 0; BIdx < Bindings.Num(); ++BIdx)
	{
		FDelegateEditorBinding Binding = Bindings[BIdx];
		bool bIsFunctionBinding = Binding.Kind == EBindingKind::Function;
		if (bIsFunctionBinding)
		{
			HighRiskFunctionBindings += 1;
		}
		else
		{
			PropertyPathBindings += 1;
		}

		FJsonObject Entry;
		Entry.SetStringField("assetPath", Assets[Idx].PackageName.ToString());
		Entry.SetStringField("targetWidget", Binding.ObjectName);
		Entry.SetStringField("propertyName", Binding.PropertyName.ToString());
		Entry.SetStringField("functionName", Binding.FunctionName.ToString());
		Entry.SetStringField("sourceProperty", Binding.SourceProperty.ToString());
		Entry.SetBoolField("isFunctionBinding", bIsFunctionBinding);
		TickBindings.AddObject(Entry);
	}
}

Report.SetNumberField("scannedWidgetBlueprints", ScannedBlueprints);
Report.SetNumberField("totalTickPollingBindings", TickBindings.Num());
Report.SetNumberField("functionBindings", HighRiskFunctionBindings);
Report.SetNumberField("propertyPathBindings", PropertyPathBindings);
Report.SetArrayField("tickBindings", TickBindings);

if (TickBindings.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Found {} per-frame FDelegateEditorBinding entries across {} WidgetBlueprints ({} function bindings).", TickBindings.Num(), ScannedBlueprints, HighRiskFunctionBindings);
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "Scanned {} WidgetBlueprints with zero per-frame property bindings.", ScannedBlueprints);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
