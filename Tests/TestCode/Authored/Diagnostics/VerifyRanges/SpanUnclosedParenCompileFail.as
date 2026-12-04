/**
 * @version v1
 * @summary Diagnostic verification for AS1002: Exact @range span on unclosed parenthesis.
 * @topic Diagnostics
 * @topic VerifyRanges
 * @topic AS1002
 */
/**
 * @begin primary-diag
 * @summary Primary AS1002 diagnostic span check.
 * @topic Diagnostics
 */
// Expected diagnostic: AS1002 (Exact @range span on unclosed parenthesis)
int32 Diag_50_AS1002_Primary()
{
	int32 Seed = 50;
	/** @range-begin diag_primary */UnknownSymbol_50/** @range-end diag_primary */ = Seed;
	return Seed;
}
/** @end */
/**
 * @begin secondary-diag
 * @summary Secondary AS1002 diagnostic span check.
 * @topic Diagnostics
 */
// Secondary range verification for AS1002
int32 Diag_50_AS1002_Secondary(int32 Input)
{
	/** @range-begin diag_secondary */MissingType_50/** @range-end diag_secondary */ BadVar = Input;
	return Input + 50;
}
/** @end */
