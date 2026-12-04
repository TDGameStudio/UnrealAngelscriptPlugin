/**
 * @version v1
 * @summary AngelscriptCLI and asCToolingSession coverage for CLI_CheckHostPackResolution.
 * @topic ToolingCLI
 */
/**
 * @begin cli-symbols
 * @summary Symbol and offset query fixture for CLI_CheckHostPackResolution.
 * @topic ToolingCLI
 */
struct F/** @range-begin cli_struct */CLI_3_CLI_CheckHostP_Item/** @range-end cli_struct */
{
	int32 Id = 3;
	int32 /** @point cli_method */Score(int32 Mul) const { return Id * Mul; }
}
bool Run_CLI_3_CLI_CheckHostP()
{
	FCLI_3_CLI_CheckHostP_Item It;
	return It.Score(3) == 9;
}
/** @end */
/**
 * @begin cli-check
 * @summary CLI check and inspection fixture for CLI_CheckHostPackResolution.
 * @topic ToolingCLI
 */
int32 CLI_3_CLI_CheckHostP_VerifyClean(int32 Input)
{
	int32 /** @point cli_local */Scaled = Input + 3;
	return /** @range-begin cli_ret */Scaled * 2/** @range-end cli_ret */;
}
/** @end */
