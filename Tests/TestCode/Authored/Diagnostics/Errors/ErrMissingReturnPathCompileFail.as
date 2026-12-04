/**
 * @version v1
 * @summary Diagnostic verification for AS2019: Non-void function missing return on branch.
 * @topic Diagnostics
 * @topic Errors
 * @topic AS2019
 */
/**
 * @begin primary-diag
 * @summary Primary AS2019 diagnostic span check.
 * @topic Diagnostics
 */
// Expected diagnostic: AS2019 (Non-void function missing return on branch)
int32 Diag_66_AS2019_Primary()
{
	int32 Seed = 66;
	/** @range-begin diag_primary */UnknownSymbol_66/** @range-end diag_primary */ = Seed;
	return Seed;
}
/** @end */
/**
 * @begin secondary-diag
 * @summary Secondary AS2019 diagnostic span check.
 * @topic Diagnostics
 */
// Secondary range verification for AS2019
int32 Diag_66_AS2019_Secondary(int32 Input)
{
	/** @range-begin diag_secondary */MissingType_66/** @range-end diag_secondary */ BadVar = Input;
	return Input + 66;
}
/** @end */
