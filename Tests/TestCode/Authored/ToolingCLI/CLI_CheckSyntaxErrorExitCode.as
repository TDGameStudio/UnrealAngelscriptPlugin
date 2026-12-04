/**
 * @version v1
 * @summary AngelscriptCLI and asCToolingSession coverage for CLI_CheckSyntaxErrorExitCode.
 * @topic ToolingCLI
 */
/**
 * @begin cli-symbols
 * @summary Symbol and offset query fixture for CLI_CheckSyntaxErrorExitCode.
 * @topic ToolingCLI
 */
struct F/** @range-begin cli_struct */CLI_4_CLI_CheckSynta_Item/** @range-end cli_struct */
{
	int32 Id = 4;
	int32 /** @point cli_method */Score(int32 Mul) const { return Id * Mul; }
}
bool Run_CLI_4_CLI_CheckSynta()
{
	FCLI_4_CLI_CheckSynta_Item It;
	return It.Score(3) == 12;
}
/** @end */
/**
 * @begin cli-check
 * @summary CLI check and inspection fixture for CLI_CheckSyntaxErrorExitCode.
 * @topic ToolingCLI
 */
int32 CLI_4_CLI_CheckSynta_VerifyClean(int32 Input)
{
	int32 /** @point cli_local */Scaled = Input + 4;
	return /** @range-begin cli_ret */Scaled * 2/** @range-end cli_ret */;
}
/** @end */
