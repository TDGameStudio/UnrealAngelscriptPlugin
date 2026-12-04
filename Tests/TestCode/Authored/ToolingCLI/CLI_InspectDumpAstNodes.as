/**
 * @version v1
 * @summary AngelscriptCLI and asCToolingSession coverage for CLI_InspectDumpAstNodes.
 * @topic ToolingCLI
 */
/**
 * @begin cli-symbols
 * @summary Symbol and offset query fixture for CLI_InspectDumpAstNodes.
 * @topic ToolingCLI
 */
struct F/** @range-begin cli_struct */CLI_12_CLI_InspectDum_Item/** @range-end cli_struct */
{
	int32 Id = 12;
	int32 /** @point cli_method */Score(int32 Mul) const { return Id * Mul; }
}
bool Run_CLI_12_CLI_InspectDum()
{
	FCLI_12_CLI_InspectDum_Item It;
	return It.Score(3) == 36;
}
/** @end */
/**
 * @begin cli-check
 * @summary CLI check and inspection fixture for CLI_InspectDumpAstNodes.
 * @topic ToolingCLI
 */
int32 CLI_12_CLI_InspectDum_VerifyClean(int32 Input)
{
	int32 /** @point cli_local */Scaled = Input + 12;
	return /** @range-begin cli_ret */Scaled * 2/** @range-end cli_ret */;
}
/** @end */
