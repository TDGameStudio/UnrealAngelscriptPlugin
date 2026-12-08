/**
 * @version v1
 * @summary Inspects UInterchangeManager and UInterchangeProjectSettings pipeline stacks to verify required project import presets are configured.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:InterchangeReimport
 *
 * check-interchange-def-pipeline-stack-config
 */
/**
 * @begin check-interchange-def-pipeline-stack-config
 * @summary Validates that Interchange is enabled and that ContentImportSettings pipeline stacks resolve valid UInterchangePipelineBase assets.
 * @topic CodeMode
 */
UInterchangeManager Manager = UInterchangeManager::GetInterchangeManagerScripted();
if (Manager == nullptr)
{
	Throw("UInterchangeManager singleton is unavailable in this editor session.");
}

TArray<FInterchangePipelineStackSummary> Stacks = InterchangeAudit::GetConfiguredPipelineStacks();
FJsonArray StackReports;
int32 MissingPresetCount = 0;

for (int32 Index = 0; Index < Stacks.Num(); ++Index)
{
	FJsonArray PipelineNames;
	for (int32 PipeIdx = 0; PipeIdx < Stacks[Index].PipelineAssetPaths.Num(); ++PipeIdx)
	{
		PipelineNames.AddString(Stacks[Index].PipelineAssetPaths[PipeIdx]);
	}

	if (Stacks[Index].UnresolvedPipelineCount > 0)
	{
		MissingPresetCount += Stacks[Index].UnresolvedPipelineCount;
	}

	FJsonObject Entry;
	Entry.SetStringField("stackName", Stacks[Index].StackName);
	Entry.SetNumberField("pipelineCount", Stacks[Index].PipelineAssetPaths.Num());
	Entry.SetNumberField("unresolvedCount", Stacks[Index].UnresolvedPipelineCount);
	Entry.SetArrayField("pipelines", PipelineNames);
	StackReports.AddObject(Entry);
}

FJsonObject Report;
Report.SetBoolField("interchangeEnabled", InterchangeAudit::IsInterchangeImportEnabled());
Report.SetNumberField("stackCount", Stacks.Num());
Report.SetNumberField("missingPresetCount", MissingPresetCount);
Report.SetArrayField("stacks", StackReports);

UE_LOGFMT(LogAngelscript, Log, "Audited {} Interchange pipeline stacks; found {} unresolved pipeline preset references.", Stacks.Num(), MissingPresetCount);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
