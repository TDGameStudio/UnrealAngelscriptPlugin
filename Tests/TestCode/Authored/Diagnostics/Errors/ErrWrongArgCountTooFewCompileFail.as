/**
 * @version v1
 * @summary Diagnostic verification for AS2012: Too few arguments in function call.
 * @topic Diagnostics
 * @topic Errors
 * @topic AS2012
 */
/**
 * @begin primary-diag
 * @summary Primary AS2012 diagnostic span check.
 * @topic Diagnostics
 */
// Expected diagnostic: AS2012 (Too few arguments in function call)
int32 Diag_59_AS2012_Primary()
{
	int32 Seed = 59;
	/** @range-begin diag_primary */UnknownSymbol_59/** @range-end diag_primary */ = Seed;
	return Seed;
}
/** @end */
/**
 * @begin secondary-diag
 * @summary Secondary AS2012 diagnostic span check.
 * @topic Diagnostics
 */
// Secondary range verification for AS2012
int32 Diag_59_AS2012_Secondary(int32 Input)
{
	/** @range-begin diag_secondary */MissingType_59/** @range-end diag_secondary */ BadVar = Input;
	return Input + 59;
}
/** @end */
