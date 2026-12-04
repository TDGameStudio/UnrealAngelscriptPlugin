/**
 * @version v1
 * @summary AngelscriptCLI and asCToolingSession coverage for CLI_InspectTypeLayoutSizes.
 * @topic ToolingCLI
 */
/**
 * @begin cli-symbols
 * @summary Symbol and offset query fixture for CLI_InspectTypeLayoutSizes.
 * @topic ToolingCLI
 */
struct F/** @range-begin cli_struct */CLI_14_CLI_InspectTyp_Item/** @range-end cli_struct */
{
	int32 Id = 14;
	int32 /** @point cli_method */Score(int32 Mul) const { return Id * Mul; }
}
bool Run_CLI_14_CLI_InspectTyp()
{
	FCLI_14_CLI_InspectTyp_Item It;
	return It.Score(3) == 42;
}
/** @end */
/**
 * @begin cli-check
 * @summary CLI check and inspection fixture for CLI_InspectTypeLayoutSizes.
 * @topic ToolingCLI
 */
int32 CLI_14_CLI_InspectTyp_VerifyClean(int32 Input)
{
	int32 /** @point cli_local */Scaled = Input + 14;
	return /** @range-begin cli_ret */Scaled * 2/** @range-end cli_ret */;
}
/** @end */
