/**
 * @version v1
 * @summary AngelscriptCLI and asCToolingSession coverage for CLI_SymbolsCrossFileRefs.
 * @topic ToolingCLI
 */
/**
 * @begin cli-symbols
 * @summary Symbol and offset query fixture for CLI_SymbolsCrossFileRefs.
 * @topic ToolingCLI
 */
struct F/** @range-begin cli_struct */CLI_20_CLI_SymbolsCro_Item/** @range-end cli_struct */
{
	int32 Id = 20;
	int32 /** @point cli_method */Score(int32 Mul) const { return Id * Mul; }
}
bool Run_CLI_20_CLI_SymbolsCro()
{
	FCLI_20_CLI_SymbolsCro_Item It;
	return It.Score(3) == 60;
}
/** @end */
/**
 * @begin cli-check
 * @summary CLI check and inspection fixture for CLI_SymbolsCrossFileRefs.
 * @topic ToolingCLI
 */
int32 CLI_20_CLI_SymbolsCro_VerifyClean(int32 Input)
{
	int32 /** @point cli_local */Scaled = Input + 20;
	return /** @range-begin cli_ret */Scaled * 2/** @range-end cli_ret */;
}
/** @end */
