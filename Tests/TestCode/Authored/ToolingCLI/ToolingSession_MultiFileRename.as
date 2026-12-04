/**
 * @version v1
 * @summary AngelscriptCLI and asCToolingSession coverage for ToolingSession_MultiFileRename.
 * @topic ToolingCLI
 */
/**
 * @begin cli-symbols
 * @summary Symbol and offset query fixture for ToolingSession_MultiFileRename.
 * @topic ToolingCLI
 */
struct F/** @range-begin cli_struct */CLI_27_ToolingSession_Item/** @range-end cli_struct */
{
	int32 Id = 27;
	int32 /** @point cli_method */Score(int32 Mul) const { return Id * Mul; }
}
bool Run_CLI_27_ToolingSession()
{
	FCLI_27_ToolingSession_Item It;
	return It.Score(3) == 81;
}
/** @end */
/**
 * @begin cli-check
 * @summary CLI check and inspection fixture for ToolingSession_MultiFileRename.
 * @topic ToolingCLI
 */
int32 CLI_27_ToolingSession_VerifyClean(int32 Input)
{
	int32 /** @point cli_local */Scaled = Input + 27;
	return /** @range-begin cli_ret */Scaled * 2/** @range-end cli_ret */;
}
/** @end */
