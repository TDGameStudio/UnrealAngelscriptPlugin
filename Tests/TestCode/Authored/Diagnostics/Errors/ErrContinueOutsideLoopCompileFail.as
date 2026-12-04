/**
 * @version v1
 * @summary Diagnostic verification for AS2025: Continue statement outside loop.
 * @topic Diagnostics
 * @topic Errors
 * @topic AS2025
 */
/**
 * @begin primary-diag
 * @summary Primary AS2025 diagnostic span check.
 * @topic Diagnostics
 */
// Expected diagnostic: AS2025 (Continue statement outside loop)
int32 Diag_72_AS2025_Primary()
{
	int32 Seed = 72;
	/** @range-begin diag_primary */UnknownSymbol_72/** @range-end diag_primary */ = Seed;
	return Seed;
}
/** @end */
/**
 * @begin secondary-diag
 * @summary Secondary AS2025 diagnostic span check.
 * @topic Diagnostics
 */
// Secondary range verification for AS2025
int32 Diag_72_AS2025_Secondary(int32 Input)
{
	/** @range-begin diag_secondary */MissingType_72/** @range-end diag_secondary */ BadVar = Input;
	return Input + 72;
}
/** @end */
