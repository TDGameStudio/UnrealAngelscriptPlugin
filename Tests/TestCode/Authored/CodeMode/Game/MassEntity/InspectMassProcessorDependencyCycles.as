/**
 * @version v1
 * @summary Inspects UMassSimulationSubsystem processor dependency graphs for unscheduled processors or unresolved execution groups.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:MassEntity
 *
 * inspect-mass-processor-dependency-cycles
 */
/**
 * @begin inspect-mass-processor-dependency-cycles
 * @summary Audits registered Mass processors for disabled execution flags, missing prerequisite groups, and phase registration errors.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for Mass processor dependency audit.");
}

UMassSimulationSubsystem SimSubsystem = MassDebug::GetSimulationSubsystem(World);
if (SimSubsystem == nullptr)
{
	Throw("UMassSimulationSubsystem is not active in the current world.");
}

TArray<FMassProcessorGraphNode> Nodes;
MassDebug::GetProcessorDependencyGraph(SimSubsystem, Nodes);

int32 ActiveNodes = 0;
FJsonArray GraphIssues;

for (int32 Index = 0; Index < Nodes.Num(); ++Index)
{
	FMassProcessorGraphNode Node = Nodes[Index];
	if (Node.bIsScheduled)
	{
		ActiveNodes += 1;
	}

	if (!Node.bIsScheduled || Node.UnresolvedPrerequisiteCount > 0 || Node.bHasDependencyCycle)
	{
		FJsonObject Issue;
		Issue.SetStringField("processorName", Node.ProcessorName);
		Issue.SetStringField("executionGroup", Node.ExecutionGroupName);
		Issue.SetBoolField("isScheduled", Node.bIsScheduled);
		Issue.SetNumberField("unresolvedPrerequisites", Node.UnresolvedPrerequisiteCount);
		Issue.SetBoolField("hasDependencyCycle", Node.bHasDependencyCycle);
		GraphIssues.AddObject(Issue);
		UE_LOGFMT(LogAngelscript, Warning, "Mass processor {} graph issue: scheduled={}, cycle={}.", Node.ProcessorName, Node.bIsScheduled, Node.bHasDependencyCycle);
	}
}

FJsonObject Report;
Report.SetNumberField("totalProcessors", Nodes.Num());
Report.SetNumberField("scheduledProcessors", ActiveNodes);
Report.SetNumberField("issueCount", GraphIssues.Num());
Report.SetArrayField("graphIssues", GraphIssues);

UE_LOGFMT(LogAngelscript, Log, "Mass processor graph audit: {}/{} scheduled, {} issues.", ActiveNodes, Nodes.Num(), GraphIssues.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
