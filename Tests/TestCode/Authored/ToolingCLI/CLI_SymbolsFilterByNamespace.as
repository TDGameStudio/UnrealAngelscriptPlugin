/**
 * @version v1
 * @summary AngelscriptCLI and asCToolingSession coverage for CLI_SymbolsFilterByNamespace.
 * @topic ToolingCLI
 */
/**
 * @begin cli-symbols
 * @summary Symbol and offset query fixture for CLI_SymbolsFilterByNamespace.
 * @topic ToolingCLI
 */
struct F/** @range-begin cli_struct */CLI_19_CLI_SymbolsFil_Item/** @range-end cli_struct */
{
	int32 Id = 19;
	int32 /** @point cli_method */Score(int32 Mul) const { return Id * Mul; }
}
bool Run_CLI_19_CLI_SymbolsFil()
{
	FCLI_19_CLI_SymbolsFil_Item It;
	return It.Score(3) == 57;
}
/** @end */
/**
 * @begin cli-check
 * @summary CLI check and inspection fixture for CLI_SymbolsFilterByNamespace.
 * @topic ToolingCLI
 */
int32 CLI_19_CLI_SymbolsFil_VerifyClean(int32 Input)
{
	int32 /** @point cli_local */Scaled = Input + 19;
	return /** @range-begin cli_ret */Scaled * 2/** @range-end cli_ret */;
}
/** @end */
