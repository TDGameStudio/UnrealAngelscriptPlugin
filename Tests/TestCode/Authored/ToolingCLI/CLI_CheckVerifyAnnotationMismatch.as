/**
 * @version v1
 * @summary AngelscriptCLI and asCToolingSession coverage for CLI_CheckVerifyAnnotationMismatch.
 * @topic ToolingCLI
 */
/**
 * @begin cli-symbols
 * @summary Symbol and offset query fixture for CLI_CheckVerifyAnnotationMismatch.
 * @topic ToolingCLI
 */
struct F/** @range-begin cli_struct */CLI_11_CLI_CheckVerif_Item/** @range-end cli_struct */
{
	int32 Id = 11;
	int32 /** @point cli_method */Score(int32 Mul) const { return Id * Mul; }
}
bool Run_CLI_11_CLI_CheckVerif()
{
	FCLI_11_CLI_CheckVerif_Item It;
	return It.Score(3) == 33;
}
/** @end */
/**
 * @begin cli-check
 * @summary CLI check and inspection fixture for CLI_CheckVerifyAnnotationMismatch.
 * @topic ToolingCLI
 */
int32 CLI_11_CLI_CheckVerif_VerifyClean(int32 Input)
{
	int32 /** @point cli_local */Scaled = Input + 11;
	return /** @range-begin cli_ret */Scaled * 2/** @range-end cli_ret */;
}
/** @end */
