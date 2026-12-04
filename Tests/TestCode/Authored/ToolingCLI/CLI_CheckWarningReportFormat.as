/**
 * @version v1
 * @summary AngelscriptCLI and asCToolingSession coverage for CLI_CheckWarningReportFormat.
 * @topic ToolingCLI
 */
/**
 * @begin cli-symbols
 * @summary Symbol and offset query fixture for CLI_CheckWarningReportFormat.
 * @topic ToolingCLI
 */
struct F/** @range-begin cli_struct */CLI_6_CLI_CheckWarni_Item/** @range-end cli_struct */
{
	int32 Id = 6;
	int32 /** @point cli_method */Score(int32 Mul) const { return Id * Mul; }
}
bool Run_CLI_6_CLI_CheckWarni()
{
	FCLI_6_CLI_CheckWarni_Item It;
	return It.Score(3) == 18;
}
/** @end */
/**
 * @begin cli-check
 * @summary CLI check and inspection fixture for CLI_CheckWarningReportFormat.
 * @topic ToolingCLI
 */
int32 CLI_6_CLI_CheckWarni_VerifyClean(int32 Input)
{
	int32 /** @point cli_local */Scaled = Input + 6;
	return /** @range-begin cli_ret */Scaled * 2/** @range-end cli_ret */;
}
/** @end */
