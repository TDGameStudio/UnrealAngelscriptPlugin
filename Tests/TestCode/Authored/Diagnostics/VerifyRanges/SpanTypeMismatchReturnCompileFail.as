/**
 * @version v1
 * @summary Diagnostic verification for AS2004: Exact @range span on incompatible return type.
 * @topic Diagnostics
 * @topic VerifyRanges
 * @topic AS2004
 */
/**
 * @begin primary-diag
 * @summary Primary AS2004 diagnostic span check.
 * @topic Diagnostics
 */
// Expected diagnostic: AS2004 (Exact @range span on incompatible return type)
int32 Diag_56_AS2004_Primary()
{
	int32 Seed = 56;
	/** @range-begin diag_primary */UnknownSymbol_56/** @range-end diag_primary */ = Seed;
	return Seed;
}
/** @end */
/**
 * @begin secondary-diag
 * @summary Secondary AS2004 diagnostic span check.
 * @topic Diagnostics
 */
// Secondary range verification for AS2004
int32 Diag_56_AS2004_Secondary(int32 Input)
{
	/** @range-begin diag_secondary */MissingType_56/** @range-end diag_secondary */ BadVar = Input;
	return Input + 56;
}
/** @end */
