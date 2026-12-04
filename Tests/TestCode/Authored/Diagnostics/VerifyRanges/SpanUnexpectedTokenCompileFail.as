/**
 * @version v1
 * @summary Diagnostic verification for AS1004: Exact @range span on unexpected token.
 * @topic Diagnostics
 * @topic VerifyRanges
 * @topic AS1004
 */
/**
 * @begin primary-diag
 * @summary Primary AS1004 diagnostic span check.
 * @topic Diagnostics
 */
// Expected diagnostic: AS1004 (Exact @range span on unexpected token)
int32 Diag_52_AS1004_Primary()
{
	int32 Seed = 52;
	/** @range-begin diag_primary */UnknownSymbol_52/** @range-end diag_primary */ = Seed;
	return Seed;
}
/** @end */
/**
 * @begin secondary-diag
 * @summary Secondary AS1004 diagnostic span check.
 * @topic Diagnostics
 */
// Secondary range verification for AS1004
int32 Diag_52_AS1004_Secondary(int32 Input)
{
	/** @range-begin diag_secondary */MissingType_52/** @range-end diag_secondary */ BadVar = Input;
	return Input + 52;
}
/** @end */
