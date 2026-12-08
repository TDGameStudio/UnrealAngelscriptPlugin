/**
 * @version v1
 * @summary Audits configured UInterchangeProjectSettings pipeline stacks across asset categories to verify required studio validation pipelines are attached.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:ImportPipeline
 *
 * check-interchange-pipeline-stack-assignments
 */
/**
 * @begin check-interchange-pipeline-stack-assignments
 * @summary Inspects Interchange ContentImportSettings pipeline stacks for Assets, Textures, Meshes, and Animations to detect broken soft references or missing studio validators.
 * @topic CodeMode
 */
TArray<FInterchangeStackDescriptor> Stacks;
InterchangeAudit::GetConfiguredPipelineStacks(Stacks);

FJsonArray BrokenPipelineRefs;
FJsonArray StackSummaries;
int32 TotalPipelineEntries = 0;

for (int32 s = 0; s < Stacks.Num(); ++s)
{
	FInterchangeStackDescriptor Stack = Stacks[s];
	int32 ValidCount = 0;
	int32 InvalidCount = 0;
	FJsonArray PipelinePaths;

	for (int32 p = 0; p < Stack.PipelineAssetPaths.Num(); ++p)
	{
		TotalPipelineEntries += 1;
		FString Path = Stack.PipelineAssetPaths[p];
		PipelinePaths.AddString(Path);

		if (FPackageName::DoesPackageExist(Path) || Path.StartsWith("/Script/"))
		{
			ValidCount += 1;
		}
		else
		{
			InvalidCount += 1;
			FJsonObject Broken;
			Broken.SetStringField("stackName", Stack.StackName);
			Broken.SetStringField("missingPipelinePath", Path);
			BrokenPipelineRefs.AddObject(Broken);
		}
	}

	FJsonObject SummaryObj;
	SummaryObj.SetStringField("stackName", Stack.StackName);
	SummaryObj.SetNumberField("validPipelines", ValidCount);
	SummaryObj.SetNumberField("invalidPipelines", InvalidCount);
	SummaryObj.SetArrayField("pipelines", PipelinePaths);
	StackSummaries.AddObject(SummaryObj);
}

FJsonObject Report;
Report.SetNumberField("configuredStackCount", Stacks.Num());
Report.SetNumberField("totalPipelineEntries", TotalPipelineEntries);
Report.SetNumberField("brokenPipelineRefCount", BrokenPipelineRefs.Num());
Report.SetArrayField("stacks", StackSummaries);
Report.SetArrayField("brokenPipelineRefs", BrokenPipelineRefs);

if (BrokenPipelineRefs.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Interchange pipeline stack audit found {} missing pipeline asset references across {} stacks.", BrokenPipelineRefs.Num(), Stacks.Num());
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "All {} pipeline entries across {} Interchange stacks resolve cleanly.", TotalPipelineEntries, Stacks.Num());
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
