/**
 * @version v1
 * @summary Diagnostic verification for AS2013: Too many arguments in function call.
 * @topic Diagnostics
 * @topic Errors
 * @topic AS2013
 */
/**
 * @begin primary-diag
 * @summary Primary AS2013 diagnostic span check.
 * @topic Diagnostics
 */
// Expected diagnostic: AS2013 (Too many arguments in function call)
int32 Diag_60_AS2013_Primary()
{
	int32 Seed = 60;
	/** @range-begin diag_primary */UnknownSymbol_60/** @range-end diag_primary */ = Seed;
	return Seed;
}
/** @end */
/**
 * @begin secondary-diag
 * @summary Secondary AS2013 diagnostic span check.
 * @topic Diagnostics
 */
// Secondary range verification for AS2013
int32 Diag_60_AS2013_Secondary(int32 Input)
{
	/** @range-begin diag_secondary */MissingType_60/** @range-end diag_secondary */ BadVar = Input;
	return Input + 60;
}
/** @end */
