/**
 * @version v1
 * @summary Compiles all project UStateTree assets via FStateTreeCompiler to surface compilation errors, warnings, and stale editor data.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:StateTreeInspect
 *
 * check-state-tree-editor-compilation-health
 */
/**
 * @begin check-state-tree-editor-compilation-health
 * @summary Runs FStateTreeCompiler against every UStateTree asset under /Game and captures FStateTreeCompilerLog errors and warnings.
 * @topic CodeMode
 */
TArray<FAssetData> Assets;
IAssetRegistry::GetAssetsByPath(n"/Game", Assets, true);

FJsonArray FailedTrees;
int32 ScannedTrees = 0;
int32 TotalErrors = 0;
int32 TotalWarnings = 0;

for (int32 Index = 0; Index < Assets.Num(); ++Index)
{
	if (Assets[Index].AssetClassPath.AssetName != n"StateTree")
	{
		continue;
	}

	UStateTree Tree = Cast<UStateTree>(Assets[Index].GetAsset());
	if (Tree == nullptr)
	{
		continue;
	}

	ScannedTrees += 1;
	FStateTreeCompileAuditResult CompileResult;
	StateTreeAudit::CompileStateTree(Tree, CompileResult);

	TotalErrors += CompileResult.ErrorCount;
	TotalWarnings += CompileResult.WarningCount;

	if (!CompileResult.bSuccess || CompileResult.WarningCount > 0 || CompileResult.bHashOutOfDate)
	{
		FJsonObject Entry;
		Entry.SetStringField("stateTreePath", Tree.GetPathName());
		Entry.SetBoolField("compileSucceeded", CompileResult.bSuccess);
		Entry.SetBoolField("compiledHashStale", CompileResult.bHashOutOfDate);
		Entry.SetNumberField("errorCount", CompileResult.ErrorCount);
		Entry.SetNumberField("warningCount", CompileResult.WarningCount);
		Entry.SetStringField("firstDiagnostic", CompileResult.FirstDiagnosticMessage);
		FailedTrees.AddObject(Entry);
	}
}

FJsonObject Report;
Report.SetNumberField("scannedStateTrees", ScannedTrees);
Report.SetNumberField("totalErrors", TotalErrors);
Report.SetNumberField("totalWarnings", TotalWarnings);
Report.SetNumberField("flaggedTreeCount", FailedTrees.Num());
Report.SetArrayField("flaggedTrees", FailedTrees);

if (TotalErrors > 0 || FailedTrees.Num() > 0)
{
	Warning(f"StateTree compilation audit flagged {FailedTrees.Num()} of {ScannedTrees} assets ({TotalErrors} errors, {TotalWarnings} warnings).");
}
else
{
	Log(f"All {ScannedTrees} UStateTree assets compiled cleanly with zero errors or warnings.");
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
