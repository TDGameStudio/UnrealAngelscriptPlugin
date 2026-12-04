/**
 * @version v1
 * @summary Diagnostic verification for AS1001: Exact @range span on missing semicolon.
 * @topic Diagnostics
 * @topic VerifyRanges
 * @topic AS1001
 */
/**
 * @begin primary-diag
 * @summary Primary AS1001 diagnostic span check.
 * @topic Diagnostics
 */
// Expected diagnostic: AS1001 (Exact @range span on missing semicolon)
int32 Diag_49_AS1001_Primary()
{
	int32 Seed = 49;
	/** @range-begin diag_primary */UnknownSymbol_49/** @range-end diag_primary */ = Seed;
	return Seed;
}
/** @end */
/**
 * @begin secondary-diag
 * @summary Secondary AS1001 diagnostic span check.
 * @topic Diagnostics
 */
// Secondary range verification for AS1001
int32 Diag_49_AS1001_Secondary(int32 Input)
{
	/** @range-begin diag_secondary */MissingType_49/** @range-end diag_secondary */ BadVar = Input;
	return Input + 49;
}
/** @end */
