/**
 * @version v1
 * @summary AngelscriptCLI and asCToolingSession coverage for CLI_InspectDumpBytecodeListing.
 * @topic ToolingCLI
 */
/**
 * @begin cli-symbols
 * @summary Symbol and offset query fixture for CLI_InspectDumpBytecodeListing.
 * @topic ToolingCLI
 */
struct F/** @range-begin cli_struct */CLI_13_CLI_InspectDum_Item/** @range-end cli_struct */
{
	int32 Id = 13;
	int32 /** @point cli_method */Score(int32 Mul) const { return Id * Mul; }
}
bool Run_CLI_13_CLI_InspectDum()
{
	FCLI_13_CLI_InspectDum_Item It;
	return It.Score(3) == 39;
}
/** @end */
/**
 * @begin cli-check
 * @summary CLI check and inspection fixture for CLI_InspectDumpBytecodeListing.
 * @topic ToolingCLI
 */
int32 CLI_13_CLI_InspectDum_VerifyClean(int32 Input)
{
	int32 /** @point cli_local */Scaled = Input + 13;
	return /** @range-begin cli_ret */Scaled * 2/** @range-end cli_ret */;
}
/** @end */
