/**
 * @version v1
 * @summary Validate every FDelegateEditorBinding in UWidgetBlueprint assets for missing target widgets, invalid source paths, or missing getter functions.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:UMGTreeInspect
 *
 * check-prop-binding-target-and-source-validity
 */
/**
 * @begin check-prop-binding-target-and-source-validity
 * @summary Checks UWidgetBlueprint::Bindings against WidgetTree objects and generated class functions to catch broken legacy UMG bindings.
 * @topic CodeMode
 */
TArray<FAssetData> Assets;
IAssetRegistry::GetAssetsByPath(FName("/Game/UI"), Assets, true);

FJsonObject Report;
FJsonArray InvalidBindings;
int32 TotalBindings = 0;

for (int32 Idx = 0; Idx < Assets.Num(); ++Idx)
{
	UWidgetBlueprint WidgetBP = Cast<UWidgetBlueprint>(Assets[Idx].GetAsset());
	if (WidgetBP == nullptr)
	{
		continue;
	}

	UWidgetTree Tree = UMGAudit::GetWidgetTree(WidgetBP);
	UClass GenClass = WidgetBP.GeneratedClass;
	if (Tree == nullptr || GenClass == nullptr)
	{
		continue;
	}

	TArray<FDelegateEditorBinding> Bindings = UMGAudit::GetPropertyBindings(WidgetBP);
	for (int32 BIdx = 0; BIdx < Bindings.Num(); ++BIdx)
	{
		TotalBindings += 1;
		FDelegateEditorBinding Binding = Bindings[BIdx];

		bool bMissingTarget = Tree.FindWidget(FName(Binding.ObjectName)) == nullptr && Binding.ObjectName != WidgetBP.GetName();
		bool bMissingFunction = Binding.Kind == EBindingKind::Function && GenClass.FindFunctionByName(Binding.FunctionName) == nullptr;
		bool bEmptyProperty = Binding.PropertyName.IsNone();

		if (bMissingTarget || bMissingFunction || bEmptyProperty)
		{
			FJsonObject Issue;
			Issue.SetStringField("assetPath", Assets[Idx].PackageName.ToString());
			Issue.SetStringField("objectName", Binding.ObjectName);
			Issue.SetStringField("propertyName", Binding.PropertyName.ToString());
			Issue.SetStringField("functionName", Binding.FunctionName.ToString());
			Issue.SetBoolField("missingTargetWidget", bMissingTarget);
			Issue.SetBoolField("missingGetterFunction", bMissingFunction);
			Issue.SetBoolField("emptyPropertyName", bEmptyProperty);
			InvalidBindings.AddObject(Issue);
		}
	}
}

Report.SetNumberField("totalBindingsValidated", TotalBindings);
Report.SetNumberField("invalidBindingCount", InvalidBindings.Num());
Report.SetArrayField("invalidBindings", InvalidBindings);

if (InvalidBindings.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Detected {} broken FDelegateEditorBinding entries out of {} checked.", InvalidBindings.Num(), TotalBindings);
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "Validated {} FDelegateEditorBinding entries with zero broken targets or functions.", TotalBindings);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
