/**
 * @version v1
 * @summary AngelscriptCLI and asCToolingSession coverage for CLI_CheckTypeErrorExitCode.
 * @topic ToolingCLI
 */
/**
 * @begin cli-symbols
 * @summary Symbol and offset query fixture for CLI_CheckTypeErrorExitCode.
 * @topic ToolingCLI
 */
struct F/** @range-begin cli_struct */CLI_5_CLI_CheckTypeE_Item/** @range-end cli_struct */
{
	int32 Id = 5;
	int32 /** @point cli_method */Score(int32 Mul) const { return Id * Mul; }
}
bool Run_CLI_5_CLI_CheckTypeE()
{
	FCLI_5_CLI_CheckTypeE_Item It;
	return It.Score(3) == 15;
}
/** @end */
/**
 * @begin cli-check
 * @summary CLI check and inspection fixture for CLI_CheckTypeErrorExitCode.
 * @topic ToolingCLI
 */
int32 CLI_5_CLI_CheckTypeE_VerifyClean(int32 Input)
{
	int32 /** @point cli_local */Scaled = Input + 5;
	return /** @range-begin cli_ret */Scaled * 2/** @range-end cli_ret */;
}
/** @end */
