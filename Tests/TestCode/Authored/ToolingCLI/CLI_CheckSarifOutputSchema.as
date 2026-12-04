/**
 * @version v1
 * @summary AngelscriptCLI and asCToolingSession coverage for CLI_CheckSarifOutputSchema.
 * @topic ToolingCLI
 */
/**
 * @begin cli-symbols
 * @summary Symbol and offset query fixture for CLI_CheckSarifOutputSchema.
 * @topic ToolingCLI
 */
struct F/** @range-begin cli_struct */CLI_9_CLI_CheckSarif_Item/** @range-end cli_struct */
{
	int32 Id = 9;
	int32 /** @point cli_method */Score(int32 Mul) const { return Id * Mul; }
}
bool Run_CLI_9_CLI_CheckSarif()
{
	FCLI_9_CLI_CheckSarif_Item It;
	return It.Score(3) == 27;
}
/** @end */
/**
 * @begin cli-check
 * @summary CLI check and inspection fixture for CLI_CheckSarifOutputSchema.
 * @topic ToolingCLI
 */
int32 CLI_9_CLI_CheckSarif_VerifyClean(int32 Input)
{
	int32 /** @point cli_local */Scaled = Input + 9;
	return /** @range-begin cli_ret */Scaled * 2/** @range-end cli_ret */;
}
/** @end */
