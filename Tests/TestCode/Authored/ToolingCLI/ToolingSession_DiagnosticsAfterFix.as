/**
 * @version v1
 * @summary AngelscriptCLI and asCToolingSession coverage for ToolingSession_DiagnosticsAfterFix.
 * @topic ToolingCLI
 */
/**
 * @begin cli-symbols
 * @summary Symbol and offset query fixture for ToolingSession_DiagnosticsAfterFix.
 * @topic ToolingCLI
 */
struct F/** @range-begin cli_struct */CLI_26_ToolingSession_Item/** @range-end cli_struct */
{
	int32 Id = 26;
	int32 /** @point cli_method */Score(int32 Mul) const { return Id * Mul; }
}
bool Run_CLI_26_ToolingSession()
{
	FCLI_26_ToolingSession_Item It;
	return It.Score(3) == 78;
}
/** @end */
/**
 * @begin cli-check
 * @summary CLI check and inspection fixture for ToolingSession_DiagnosticsAfterFix.
 * @topic ToolingCLI
 */
int32 CLI_26_ToolingSession_VerifyClean(int32 Input)
{
	int32 /** @point cli_local */Scaled = Input + 26;
	return /** @range-begin cli_ret */Scaled * 2/** @range-end cli_ret */;
}
/** @end */
