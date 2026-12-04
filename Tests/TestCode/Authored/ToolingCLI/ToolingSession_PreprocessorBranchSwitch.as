/**
 * @version v1
 * @summary AngelscriptCLI and asCToolingSession coverage for ToolingSession_PreprocessorBranchSwitch.
 * @topic ToolingCLI
 */
/**
 * @begin cli-symbols
 * @summary Symbol and offset query fixture for ToolingSession_PreprocessorBranchSwitch.
 * @topic ToolingCLI
 */
struct F/** @range-begin cli_struct */CLI_28_ToolingSession_Item/** @range-end cli_struct */
{
	int32 Id = 28;
	int32 /** @point cli_method */Score(int32 Mul) const { return Id * Mul; }
}
bool Run_CLI_28_ToolingSession()
{
	FCLI_28_ToolingSession_Item It;
	return It.Score(3) == 84;
}
/** @end */
/**
 * @begin cli-check
 * @summary CLI check and inspection fixture for ToolingSession_PreprocessorBranchSwitch.
 * @topic ToolingCLI
 */
int32 CLI_28_ToolingSession_VerifyClean(int32 Input)
{
	int32 /** @point cli_local */Scaled = Input + 28;
	return /** @range-begin cli_ret */Scaled * 2/** @range-end cli_ret */;
}
/** @end */
