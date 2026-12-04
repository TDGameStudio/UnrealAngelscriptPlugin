/**
 * @version v1
 * @summary Diagnostic verification for AS2002: Exact @range span on unknown type name.
 * @topic Diagnostics
 * @topic VerifyRanges
 * @topic AS2002
 */
/**
 * @begin primary-diag
 * @summary Primary AS2002 diagnostic span check.
 * @topic Diagnostics
 */
// Expected diagnostic: AS2002 (Exact @range span on unknown type name)
int32 Diag_54_AS2002_Primary()
{
	int32 Seed = 54;
	/** @range-begin diag_primary */UnknownSymbol_54/** @range-end diag_primary */ = Seed;
	return Seed;
}
/** @end */
/**
 * @begin secondary-diag
 * @summary Secondary AS2002 diagnostic span check.
 * @topic Diagnostics
 */
// Secondary range verification for AS2002
int32 Diag_54_AS2002_Secondary(int32 Input)
{
	/** @range-begin diag_secondary */MissingType_54/** @range-end diag_secondary */ BadVar = Input;
	return Input + 54;
}
/** @end */
