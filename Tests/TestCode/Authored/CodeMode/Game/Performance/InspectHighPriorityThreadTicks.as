/**
 * @version v1
 * @summary Audit FTickFunction priority inflation and main-thread pinning by inspecting bHighPriority and bRunOnAnyThread flags.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:RuntimeDeepDebug
 *
 * inspect-high-priority-thread-ticks
 */
/**
 * @begin inspect-high-priority-thread-ticks
 * @summary Counts high-priority and worker-thread-eligible tick functions in FTickTaskManager and flags excessive high-priority share.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for tick priority and thread affinity audit.");
}

auto TickFunctions = TickGraph::GetRegisteredTickFunctions(World);
int32 EnabledCount = 0;
int32 HighPriorityCount = 0;
int32 RunOnAnyThreadCount = 0;
int32 GameThreadOnlyCount = 0;
FJsonArray HighPrioritySamples;

for (int32 Idx = 0; Idx < TickFunctions.Num(); ++Idx)
{
	auto Fn = TickFunctions[Idx];
	if (!Fn.bTickEnabled)
	{
		continue;
	}

	EnabledCount += 1;
	if (Fn.bHighPriority)
	{
		HighPriorityCount += 1;
		if (HighPrioritySamples.Num() < 40)
		{
			FJsonObject Item;
			Item.SetStringField("ownerName", Fn.OwnerName);
			Item.SetStringField("ownerClass", Fn.OwnerClassName);
			Item.SetStringField("tickGroup", FString::Format("{}", Fn.TickGroup));
			Item.SetBoolField("runOnAnyThread", Fn.bRunOnAnyThread);
			HighPrioritySamples.AddObject(Item);
		}
	}

	if (Fn.bRunOnAnyThread)
	{
		RunOnAnyThreadCount += 1;
	}
	else
	{
		GameThreadOnlyCount += 1;
	}
}

float64 HighPriorityRatio = EnabledCount > 0 ? float64(HighPriorityCount) / float64(EnabledCount) : 0.0;
float64 AnyThreadRatio = EnabledCount > 0 ? float64(RunOnAnyThreadCount) / float64(EnabledCount) : 0.0;

FJsonObject Report;
Report.SetStringField("world", World.GetName());
Report.SetNumberField("enabledTickFunctions", EnabledCount);
Report.SetNumberField("highPriorityCount", HighPriorityCount);
Report.SetNumberField("highPriorityRatio", HighPriorityRatio);
Report.SetNumberField("runOnAnyThreadCount", RunOnAnyThreadCount);
Report.SetNumberField("runOnAnyThreadRatio", AnyThreadRatio);
Report.SetNumberField("gameThreadOnlyCount", GameThreadOnlyCount);
Report.SetBoolField("priorityInflationDetected", HighPriorityRatio > 0.25);
Report.SetArrayField("highPrioritySamples", HighPrioritySamples);

UE_LOGFMT(LogAngelscript, Log, "Tick priority/thread audit: {}/{} high-priority, {}/{} any-thread.", HighPriorityCount, EnabledCount, RunOnAnyThreadCount, EnabledCount);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
