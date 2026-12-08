/**
 * @version v1
 * @summary Audit FPlatformMemory physical, virtual, available, and peak memory statistics against runtime platform budgets.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:RuntimeDeepDebug
 *
 * check-platform-memory-budget
 */
/**
 * @begin check-platform-memory-budget
 * @summary Queries FPlatformMemory::GetStats(), converts bytes to megabytes, and evaluates physical and virtual usage against budget thresholds.
 * @topic CodeMode
 */
FPlatformMemoryStats Stats = FPlatformMemory::GetStats();
float BytesPerMB = 1024.0f * 1024.0f;

float UsedPhysicalMB = float(Stats.UsedPhysical) / BytesPerMB;
float PeakPhysicalMB = float(Stats.PeakUsedPhysical) / BytesPerMB;
float AvailPhysicalMB = float(Stats.AvailablePhysical) / BytesPerMB;
float UsedVirtualMB = float(Stats.UsedVirtual) / BytesPerMB;
float PeakVirtualMB = float(Stats.PeakUsedVirtual) / BytesPerMB;

float PhysicalBudgetMB = 4096.0f;
float VirtualBudgetMB = 8192.0f;
bool bPhysicalOverBudget = UsedPhysicalMB > PhysicalBudgetMB;
bool bVirtualOverBudget = UsedVirtualMB > VirtualBudgetMB;

FJsonObject Report;
Report.SetNumberField("usedPhysicalMB", UsedPhysicalMB);
Report.SetNumberField("peakUsedPhysicalMB", PeakPhysicalMB);
Report.SetNumberField("availablePhysicalMB", AvailPhysicalMB);
Report.SetNumberField("usedVirtualMB", UsedVirtualMB);
Report.SetNumberField("peakUsedVirtualMB", PeakVirtualMB);
Report.SetNumberField("physicalBudgetMB", PhysicalBudgetMB);
Report.SetNumberField("virtualBudgetMB", VirtualBudgetMB);
Report.SetBoolField("physicalOverBudget", bPhysicalOverBudget);
Report.SetBoolField("virtualOverBudget", bVirtualOverBudget);

if (bPhysicalOverBudget || bVirtualOverBudget)
{
	UE_LOGFMT(LogAngelscript, Warning, "Platform memory budget exceeded: Physical {}/{} MB, Virtual {}/{} MB.", UsedPhysicalMB, PhysicalBudgetMB, UsedVirtualMB, VirtualBudgetMB);
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "Platform memory within budget: Physical {} MB (peak {} MB), Virtual {} MB.", UsedPhysicalMB, PeakPhysicalMB, UsedVirtualMB);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
