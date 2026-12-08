/**
 * @version v1
 * @summary Inspects active and pooled AngelScript VM execution contexts via UAngelscriptDebugToolset to detect deep stacks or leaked contexts.
 * @topic CodeMode
 * @topic CodeModeBind
 * @topic Status:PendingBind
 * @topic Fixture:SharedOnly
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ToolsetDiagnostics
 *
 * inspect-debug-toolset-active-vm-context-pool
 */
/**
 * @begin inspect-debug-toolset-active-vm-context-pool
 * @summary Queries UAngelscriptDebugToolset::GetVmContextSnapshots to audit active callstack depths, states, and pooled context counts.
 * @topic CodeMode
 */
TArray<FAngelscriptVmContextSnapshot> Contexts;
UAngelscriptDebugToolset::GetVmContextSnapshots(Contexts);

int32 ActiveCount = 0;
int32 SuspendedCount = 0;
int32 ExceptionCount = 0;
int32 MaxStackDepth = 0;
FJsonArray DeepContexts;

for (int32 Index = 0; Index < Contexts.Num(); ++Index)
{
	FAngelscriptVmContextSnapshot Ctx = Contexts[Index];
	if (Ctx.State == "Active")
	{
		ActiveCount += 1;
	}
	else if (Ctx.State == "Suspended")
	{
		SuspendedCount += 1;
	}
	else if (Ctx.State == "Exception")
	{
		ExceptionCount += 1;
	}

	if (Ctx.CallstackDepth > MaxStackDepth)
	{
		MaxStackDepth = Ctx.CallstackDepth;
	}

	if ((Ctx.CallstackDepth >= 12 || Ctx.State == "Exception") && DeepContexts.Num() < 25)
	{
		FJsonObject Item;
		Item.SetNumberField("contextId", Ctx.ContextId);
		Item.SetStringField("state", Ctx.State);
		Item.SetNumberField("callstackDepth", Ctx.CallstackDepth);
		Item.SetStringField("topFunction", Ctx.TopFunctionName);
		DeepContexts.AddObject(Item);
	}
}

FJsonObject Report;
Report.SetNumberField("totalSnapshots", Contexts.Num());
Report.SetNumberField("activeCount", ActiveCount);
Report.SetNumberField("suspendedCount", SuspendedCount);
Report.SetNumberField("exceptionCount", ExceptionCount);
Report.SetNumberField("maxStackDepth", MaxStackDepth);
Report.SetArrayField("flaggedContexts", DeepContexts);

UE_LOGFMT(LogAngelscript, Log, "VM context pool audit: {} contexts ({} active, {} suspended, {} exception, maxDepth={}).", Contexts.Num(), ActiveCount, SuspendedCount, ExceptionCount, MaxStackDepth);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
