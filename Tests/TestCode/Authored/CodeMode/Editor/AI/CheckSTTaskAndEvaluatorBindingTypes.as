/**
 * @version v1
 * @summary Validates FStateTreePropertyBindings on evaluators, global tasks, and state tasks for broken property paths and type mismatches.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:StateTreeInspect
 *
 * check-st-task-and-evaluator-binding-types
 */
/**
 * @begin check-st-task-and-evaluator-binding-types
 * @summary Inspects UStateTreeEditorData property bindings across all /Game UStateTree assets to catch unresolved source/target paths, incompatible property types, and unbound required inputs.
 * @topic CodeMode
 */
TArray<FAssetData> Assets;
IAssetRegistry::GetAssetsByPath(FName("/Game"), Assets, true);

FJsonArray Violations;
int32 ScannedTrees = 0;
int32 BrokenPathCount = 0;
int32 TypeMismatchCount = 0;
int32 UnboundInputCount = 0;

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
	TArray<FString> OwnerNodeNames;
	TArray<FString> SourcePaths;
	TArray<FString> TargetPaths;
	TArray<FString> DiagnosticKinds;
	StateTreeAudit::AuditTaskAndEvaluatorBindings(Tree, OwnerNodeNames, SourcePaths, TargetPaths, DiagnosticKinds);

	for (int32 BIdx = 0; BIdx < DiagnosticKinds.Num(); ++BIdx)
	{
		FString Kind = DiagnosticKinds[BIdx];
		if (Kind == "BrokenPropertyPath")
		{
			BrokenPathCount += 1;
		}
		else if (Kind == "BindingTypeMismatch")
		{
			TypeMismatchCount += 1;
		}
		else if (Kind == "UnboundRequiredInput")
		{
			UnboundInputCount += 1;
		}

		FJsonObject Item;
		Item.SetStringField("stateTreePath", Tree.GetPathName());
		Item.SetStringField("ownerNode", OwnerNodeNames[BIdx]);
		Item.SetStringField("sourcePath", SourcePaths[BIdx]);
		Item.SetStringField("targetPath", TargetPaths[BIdx]);
		Item.SetStringField("issue", Kind);
		Violations.AddObject(Item);
	}
}

FJsonObject Report;
Report.SetNumberField("scannedStateTrees", ScannedTrees);
Report.SetNumberField("brokenPathCount", BrokenPathCount);
Report.SetNumberField("typeMismatchCount", TypeMismatchCount);
Report.SetNumberField("unboundInputCount", UnboundInputCount);
Report.SetArrayField("violations", Violations);

if (Violations.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Found {} StateTree binding errors ({} broken paths, {} type mismatches, {} unbound inputs).", Violations.Num(), BrokenPathCount, TypeMismatchCount, UnboundInputCount);
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "All evaluator and task property bindings across {} UStateTree assets resolved with matching types.", ScannedTrees);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
