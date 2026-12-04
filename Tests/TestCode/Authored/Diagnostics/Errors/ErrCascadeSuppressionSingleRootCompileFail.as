/**
 * @version v1
 * @summary Diagnostic verification for AS2028: Single undeclared symbol does not spam cascade errors.
 * @topic Diagnostics
 * @topic Errors
 * @topic AS2028
 */
/**
 * @begin primary-diag
 * @summary Primary AS2028 diagnostic span check.
 * @topic Diagnostics
 */
// Expected diagnostic: AS2028 (Single undeclared symbol does not spam cascade errors)
int32 Diag_75_AS2028_Primary()
{
	int32 Seed = 75;
	/** @range-begin diag_primary */UnknownSymbol_75/** @range-end diag_primary */ = Seed;
	return Seed;
}
/** @end */
/**
 * @begin secondary-diag
 * @summary Secondary AS2028 diagnostic span check.
 * @topic Diagnostics
 */
// Secondary range verification for AS2028
int32 Diag_75_AS2028_Secondary(int32 Input)
{
	/** @range-begin diag_secondary */MissingType_75/** @range-end diag_secondary */ BadVar = Input;
	return Input + 75;
}
/** @end */
