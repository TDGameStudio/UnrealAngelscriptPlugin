/**
 * @version v1
 * @summary Audits UStateTreeEditorData EditorBindings, Evaluators, and GlobalTasks for broken property paths and type-mismatched bindings.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:StateTreeInspect
 *
 * check-st-property-bindings-and-evaluators
 */
/**
 * @begin check-st-property-bindings-and-evaluators
 * @summary Validates every FStateTreePropertyPathBinding in UStateTreeEditorData::EditorBindings against resolved source and target structs.
 * @topic CodeMode
 */
TArray<FAssetData> Assets;
IAssetRegistry::GetAssetsByPath(FName("/Game"), Assets, true);

FJsonArray BrokenBindings;
int32 ScannedTrees = 0;
int32 TotalBindingsChecked = 0;

for (int32 Index = 0; Index < Assets.Num(); ++Index)
{
	if (Assets[Index].AssetClassPath.AssetName != FName("StateTree"))
	{
		continue;
	}

	UStateTree Tree = Cast<UStateTree>(Assets[Index].GetAsset());
	if (Tree == nullptr)
	{
		continue;
	}

	ScannedTrees += 1;
	TArray<FStateTreeBindingAuditInfo> Bindings;
	StateTreeAudit::ValidateEditorPropertyBindings(Tree, Bindings);

	for (int32 BIdx = 0; BIdx < Bindings.Num(); ++BIdx)
	{
		TotalBindingsChecked += 1;
		FStateTreeBindingAuditInfo Binding = Bindings[BIdx];

		if (!Binding.bSourcePathValid || !Binding.bTargetPathValid || !Binding.bTypesCompatible)
		{
			FJsonObject Entry;
			Entry.SetStringField("stateTreePath", Tree.GetPathName());
			Entry.SetStringField("sourcePath", Binding.SourcePathString);
			Entry.SetStringField("targetPath", Binding.TargetPathString);
			Entry.SetBoolField("sourcePathValid", Binding.bSourcePathValid);
			Entry.SetBoolField("targetPathValid", Binding.bTargetPathValid);
			Entry.SetBoolField("typesCompatible", Binding.bTypesCompatible);
			BrokenBindings.AddObject(Entry);
		}
	}
}

FJsonObject Report;
Report.SetNumberField("scannedStateTrees", ScannedTrees);
Report.SetNumberField("totalBindingsChecked", TotalBindingsChecked);
Report.SetNumberField("brokenBindingCount", BrokenBindings.Num());
Report.SetArrayField("brokenBindings", BrokenBindings);

if (BrokenBindings.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Found {} broken or type-mismatched StateTree property bindings across {} trees.", BrokenBindings.Num(), ScannedTrees);
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "All {} StateTree editor property bindings across {} trees resolved with compatible types.", TotalBindingsChecked, ScannedTrees);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
