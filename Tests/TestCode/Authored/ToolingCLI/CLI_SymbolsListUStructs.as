/**
 * @version v1
 * @summary AngelscriptCLI and asCToolingSession coverage for CLI_SymbolsListUStructs.
 * @topic ToolingCLI
 */
/**
 * @begin cli-symbols
 * @summary Symbol and offset query fixture for CLI_SymbolsListUStructs.
 * @topic ToolingCLI
 */
struct F/** @range-begin cli_struct */CLI_16_CLI_SymbolsLis_Item/** @range-end cli_struct */
{
	int32 Id = 16;
	int32 /** @point cli_method */Score(int32 Mul) const { return Id * Mul; }
}
bool Run_CLI_16_CLI_SymbolsLis()
{
	FCLI_16_CLI_SymbolsLis_Item It;
	return It.Score(3) == 48;
}
/** @end */
/**
 * @begin cli-check
 * @summary CLI check and inspection fixture for CLI_SymbolsListUStructs.
 * @topic ToolingCLI
 */
int32 CLI_16_CLI_SymbolsLis_VerifyClean(int32 Input)
{
	int32 /** @point cli_local */Scaled = Input + 16;
	return /** @range-begin cli_ret */Scaled * 2/** @range-end cli_ret */;
}
/** @end */
