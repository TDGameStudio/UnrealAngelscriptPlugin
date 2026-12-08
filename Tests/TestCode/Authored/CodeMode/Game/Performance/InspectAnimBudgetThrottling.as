/**
 * @version v1
 * @summary Audit Animation Budget Allocator frame budget utilization, significance throttling, and interpolated component counts.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:RuntimeDeepDebug
 * @topic Cap:AnimAudioNiagara
 *
 * inspect-anim-budget-throttling
 */
/**
 * @begin inspect-anim-budget-throttling
 * @summary Inspects IAnimationBudgetAllocator runtime stats to verify animation CPU cost stays within budget and reduced-work throttling activates.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for Animation Budget Allocator audit.");
}

auto BudgetStats = AnimBudgetDebug::GetBudgetAllocatorStats(World);
float64 BudgetUtilPct = BudgetStats.BudgetInMs > 0.01
	? (BudgetStats.ActualWorkMs / BudgetStats.BudgetInMs) * 100.0
	: 0.0;
float64 ReducedWorkPct = BudgetStats.RegisteredComponentCount > 0
	? (float64(BudgetStats.ReducedWorkComponentCount) / float64(BudgetStats.RegisteredComponentCount)) * 100.0
	: 0.0;

bool bOverBudget = BudgetStats.ActualWorkMs > BudgetStats.BudgetInMs;
bool bAllocatorDisabled = !BudgetStats.bIsEnabled;

FJsonObject Report;
Report.SetStringField("world", World.GetName());
Report.SetBoolField("allocatorEnabled", BudgetStats.bIsEnabled);
Report.SetNumberField("budgetMs", BudgetStats.BudgetInMs);
Report.SetNumberField("actualWorkMs", BudgetStats.ActualWorkMs);
Report.SetNumberField("budgetUtilizationPct", BudgetUtilPct);
Report.SetNumberField("registeredComponents", BudgetStats.RegisteredComponentCount);
Report.SetNumberField("fullRateComponents", BudgetStats.FullRateComponentCount);
Report.SetNumberField("interpolatedComponents", BudgetStats.InterpolatedComponentCount);
Report.SetNumberField("reducedWorkComponents", BudgetStats.ReducedWorkComponentCount);
Report.SetNumberField("reducedWorkPct", ReducedWorkPct);
Report.SetNumberField("averageWorkUnitMs", BudgetStats.AverageWorkUnitMs);
Report.SetBoolField("overBudgetFlag", bOverBudget);

if (bAllocatorDisabled || bOverBudget)
{
	UE_LOGFMT(LogAngelscript, Warning, "Animation Budget Allocator alert: enabled={}, work={}/{}ms.", BudgetStats.bIsEnabled, BudgetStats.ActualWorkMs, BudgetStats.BudgetInMs);
}
UE_LOGFMT(LogAngelscript, Log, "AnimBudgetAllocator: {}/{}ms ({}%), {} registered ({}% reduced).", BudgetStats.ActualWorkMs, BudgetStats.BudgetInMs, BudgetUtilPct, BudgetStats.RegisteredComponentCount, ReducedWorkPct);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
