/**
 * @version v1
 * @summary AngelscriptCLI and asCToolingSession coverage for ToolingSession_LargeFileLatency.
 * @topic ToolingCLI
 */
/**
 * @begin cli-symbols
 * @summary Symbol and offset query fixture for ToolingSession_LargeFileLatency.
 * @topic ToolingCLI
 */
struct F/** @range-begin cli_struct */CLI_30_ToolingSession_Item/** @range-end cli_struct */
{
	int32 Id = 30;
	int32 /** @point cli_method */Score(int32 Mul) const { return Id * Mul; }
}
bool Run_CLI_30_ToolingSession()
{
	FCLI_30_ToolingSession_Item It;
	return It.Score(3) == 90;
}
/** @end */
/**
 * @begin cli-check
 * @summary CLI check and inspection fixture for ToolingSession_LargeFileLatency.
 * @topic ToolingCLI
 */
int32 CLI_30_ToolingSession_VerifyClean(int32 Input)
{
	int32 /** @point cli_local */Scaled = Input + 30;
	return /** @range-begin cli_ret */Scaled * 2/** @range-end cli_ret */;
}
/** @end */
