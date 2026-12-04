/**
 * @version v1
 * @summary Diagnostic verification for AS1003: Exact @range span on unclosed block brace.
 * @topic Diagnostics
 * @topic VerifyRanges
 * @topic AS1003
 */
/**
 * @begin primary-diag
 * @summary Primary AS1003 diagnostic span check.
 * @topic Diagnostics
 */
// Expected diagnostic: AS1003 (Exact @range span on unclosed block brace)
int32 Diag_51_AS1003_Primary()
{
	int32 Seed = 51;
	/** @range-begin diag_primary */UnknownSymbol_51/** @range-end diag_primary */ = Seed;
	return Seed;
}
/** @end */
/**
 * @begin secondary-diag
 * @summary Secondary AS1003 diagnostic span check.
 * @topic Diagnostics
 */
// Secondary range verification for AS1003
int32 Diag_51_AS1003_Secondary(int32 Input)
{
	/** @range-begin diag_secondary */MissingType_51/** @range-end diag_secondary */ BadVar = Input;
	return Input + 51;
}
/** @end */
