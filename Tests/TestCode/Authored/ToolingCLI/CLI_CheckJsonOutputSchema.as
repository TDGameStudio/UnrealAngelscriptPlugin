/**
 * @version v1
 * @summary AngelscriptCLI and asCToolingSession coverage for CLI_CheckJsonOutputSchema.
 * @topic ToolingCLI
 */
/**
 * @begin cli-symbols
 * @summary Symbol and offset query fixture for CLI_CheckJsonOutputSchema.
 * @topic ToolingCLI
 */
struct F/** @range-begin cli_struct */CLI_8_CLI_CheckJsonO_Item/** @range-end cli_struct */
{
	int32 Id = 8;
	int32 /** @point cli_method */Score(int32 Mul) const { return Id * Mul; }
}
bool Run_CLI_8_CLI_CheckJsonO()
{
	FCLI_8_CLI_CheckJsonO_Item It;
	return It.Score(3) == 24;
}
/** @end */
/**
 * @begin cli-check
 * @summary CLI check and inspection fixture for CLI_CheckJsonOutputSchema.
 * @topic ToolingCLI
 */
int32 CLI_8_CLI_CheckJsonO_VerifyClean(int32 Input)
{
	int32 /** @point cli_local */Scaled = Input + 8;
	return /** @range-begin cli_ret */Scaled * 2/** @range-end cli_ret */;
}
/** @end */
