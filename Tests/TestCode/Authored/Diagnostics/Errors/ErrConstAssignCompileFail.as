/**
 * @version v1
 * @summary Diagnostic verification for AS2014: Assigning to a const local variable.
 * @topic Diagnostics
 * @topic Errors
 * @topic AS2014
 */
/**
 * @begin primary-diag
 * @summary Primary AS2014 diagnostic span check.
 * @topic Diagnostics
 */
// Expected diagnostic: AS2014 (Assigning to a const local variable)
int32 Diag_61_AS2014_Primary()
{
	int32 Seed = 61;
	/** @range-begin diag_primary */UnknownSymbol_61/** @range-end diag_primary */ = Seed;
	return Seed;
}
/** @end */
/**
 * @begin secondary-diag
 * @summary Secondary AS2014 diagnostic span check.
 * @topic Diagnostics
 */
// Secondary range verification for AS2014
int32 Diag_61_AS2014_Secondary(int32 Input)
{
	/** @range-begin diag_secondary */MissingType_61/** @range-end diag_secondary */ BadVar = Input;
	return Input + 61;
}
/** @end */
