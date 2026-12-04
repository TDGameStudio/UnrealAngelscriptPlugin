/**
 * @version v1
 * @summary AngelscriptCLI and asCToolingSession coverage for CLI_CheckCleanMultiModule.
 * @topic ToolingCLI
 */
/**
 * @begin cli-symbols
 * @summary Symbol and offset query fixture for CLI_CheckCleanMultiModule.
 * @topic ToolingCLI
 */
struct F/** @range-begin cli_struct */CLI_2_CLI_CheckClean_Item/** @range-end cli_struct */
{
	int32 Id = 2;
	int32 /** @point cli_method */Score(int32 Mul) const { return Id * Mul; }
}
bool Run_CLI_2_CLI_CheckClean()
{
	FCLI_2_CLI_CheckClean_Item It;
	return It.Score(3) == 6;
}
/** @end */
/**
 * @begin cli-check
 * @summary CLI check and inspection fixture for CLI_CheckCleanMultiModule.
 * @topic ToolingCLI
 */
int32 CLI_2_CLI_CheckClean_VerifyClean(int32 Input)
{
	int32 /** @point cli_local */Scaled = Input + 2;
	return /** @range-begin cli_ret */Scaled * 2/** @range-end cli_ret */;
}
/** @end */
