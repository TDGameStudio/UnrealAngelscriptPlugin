/**
 * @version v1
 * @summary Exercises runtime Throw exception reporting and verifies exact source line mapping alongside pre-throw diagnostic logs.
 * @topic CodeMode
 * @topic CodeModeBind
 * @topic Status:SupportedNow
 * @topic Fixture:SharedOnly
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecutionException
 * @topic CodeModeNegative
 * @topic Cap:RuntimeExceptions
 *
 * map-runtime-throw-to-exact-source-line
 */
/**
 * @begin map-runtime-throw-to-exact-source-line
 * @summary Validates a threshold invariant, logs checkpoints, and invokes Throw on a deterministic line to verify runtime exception attribution.
 * @topic CodeMode
 */
int32 ConfiguredBudgetKb = -128;
UE_LOGFMT(LogAngelscript, Log, "Pre-throw checkpoint: validating memory budget threshold.");

if (ConfiguredBudgetKb < 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Invalid negative budget threshold detected: {} KB.", ConfiguredBudgetKb);
	Throw("Invariant violated: ConfiguredBudgetKb must be non-negative.");
}

FJsonObject Report;
Report.SetNumberField("budgetKb", ConfiguredBudgetKb);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
