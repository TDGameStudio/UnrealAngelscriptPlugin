/**
 * @version v1
 * @summary Diagnostic verification for AS2003: Exact @range span on incompatible assignment.
 * @topic Diagnostics
 * @topic VerifyRanges
 * @topic AS2003
 */
/**
 * @begin primary-diag
 * @summary Primary AS2003 diagnostic span check.
 * @topic Diagnostics
 */
// Expected diagnostic: AS2003 (Exact @range span on incompatible assignment)
int32 Diag_55_AS2003_Primary()
{
	int32 Seed = 55;
	/** @range-begin diag_primary */UnknownSymbol_55/** @range-end diag_primary */ = Seed;
	return Seed;
}
/** @end */
/**
 * @begin secondary-diag
 * @summary Secondary AS2003 diagnostic span check.
 * @topic Diagnostics
 */
// Secondary range verification for AS2003
int32 Diag_55_AS2003_Secondary(int32 Input)
{
	/** @range-begin diag_secondary */MissingType_55/** @range-end diag_secondary */ BadVar = Input;
	return Input + 55;
}
/** @end */
