/**
 * @version v1
 * @summary AngelscriptCLI and asCToolingSession coverage for CLI_SymbolsListUClasses.
 * @topic ToolingCLI
 */
/**
 * @begin cli-symbols
 * @summary Symbol and offset query fixture for CLI_SymbolsListUClasses.
 * @topic ToolingCLI
 */
struct F/** @range-begin cli_struct */CLI_15_CLI_SymbolsLis_Item/** @range-end cli_struct */
{
	int32 Id = 15;
	int32 /** @point cli_method */Score(int32 Mul) const { return Id * Mul; }
}
bool Run_CLI_15_CLI_SymbolsLis()
{
	FCLI_15_CLI_SymbolsLis_Item It;
	return It.Score(3) == 45;
}
/** @end */
/**
 * @begin cli-check
 * @summary CLI check and inspection fixture for CLI_SymbolsListUClasses.
 * @topic ToolingCLI
 */
int32 CLI_15_CLI_SymbolsLis_VerifyClean(int32 Input)
{
	int32 /** @point cli_local */Scaled = Input + 15;
	return /** @range-begin cli_ret */Scaled * 2/** @range-end cli_ret */;
}
/** @end */
