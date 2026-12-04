/**
 * @version v1
 * @summary AngelscriptCLI and asCToolingSession coverage for CLI_CheckVerifyAnnotationPass.
 * @topic ToolingCLI
 */
/**
 * @begin cli-symbols
 * @summary Symbol and offset query fixture for CLI_CheckVerifyAnnotationPass.
 * @topic ToolingCLI
 */
struct F/** @range-begin cli_struct */CLI_10_CLI_CheckVerif_Item/** @range-end cli_struct */
{
	int32 Id = 10;
	int32 /** @point cli_method */Score(int32 Mul) const { return Id * Mul; }
}
bool Run_CLI_10_CLI_CheckVerif()
{
	FCLI_10_CLI_CheckVerif_Item It;
	return It.Score(3) == 30;
}
/** @end */
/**
 * @begin cli-check
 * @summary CLI check and inspection fixture for CLI_CheckVerifyAnnotationPass.
 * @topic ToolingCLI
 */
int32 CLI_10_CLI_CheckVerif_VerifyClean(int32 Input)
{
	int32 /** @point cli_local */Scaled = Input + 10;
	return /** @range-begin cli_ret */Scaled * 2/** @range-end cli_ret */;
}
/** @end */
