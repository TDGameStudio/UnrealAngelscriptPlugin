/**
 * @version v1
 * @summary Diagnostic verification for AS2017: Passing const variable to &inout parameter.
 * @topic Diagnostics
 * @topic Errors
 * @topic AS2017
 */
/**
 * @begin primary-diag
 * @summary Primary AS2017 diagnostic span check.
 * @topic Diagnostics
 */
// Expected diagnostic: AS2017 (Passing const variable to &inout parameter)
int32 Diag_64_AS2017_Primary()
{
	int32 Seed = 64;
	/** @range-begin diag_primary */UnknownSymbol_64/** @range-end diag_primary */ = Seed;
	return Seed;
}
/** @end */
/**
 * @begin secondary-diag
 * @summary Secondary AS2017 diagnostic span check.
 * @topic Diagnostics
 */
// Secondary range verification for AS2017
int32 Diag_64_AS2017_Secondary(int32 Input)
{
	/** @range-begin diag_secondary */MissingType_64/** @range-end diag_secondary */ BadVar = Input;
	return Input + 64;
}
/** @end */
