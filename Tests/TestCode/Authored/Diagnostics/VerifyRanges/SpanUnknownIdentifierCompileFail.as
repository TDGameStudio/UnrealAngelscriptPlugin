/**
 * @version v1
 * @summary Diagnostic verification for AS2001: Exact @range span on undeclared identifier.
 * @topic Diagnostics
 * @topic VerifyRanges
 * @topic AS2001
 */
/**
 * @begin primary-diag
 * @summary Primary AS2001 diagnostic span check.
 * @topic Diagnostics
 */
// Expected diagnostic: AS2001 (Exact @range span on undeclared identifier)
int32 Diag_53_AS2001_Primary()
{
	int32 Seed = 53;
	/** @range-begin diag_primary */UnknownSymbol_53/** @range-end diag_primary */ = Seed;
	return Seed;
}
/** @end */
/**
 * @begin secondary-diag
 * @summary Secondary AS2001 diagnostic span check.
 * @topic Diagnostics
 */
// Secondary range verification for AS2001
int32 Diag_53_AS2001_Secondary(int32 Input)
{
	/** @range-begin diag_secondary */MissingType_53/** @range-end diag_secondary */ BadVar = Input;
	return Input + 53;
}
/** @end */
