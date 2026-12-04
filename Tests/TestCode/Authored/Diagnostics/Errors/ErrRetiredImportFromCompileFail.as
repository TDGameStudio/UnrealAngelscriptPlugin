/**
 * @version v1
 * @summary Diagnostic verification for AS2031: Retired import from syntax rejected.
 * @topic Diagnostics
 * @topic Errors
 * @topic AS2031
 */
/**
 * @begin primary-diag
 * @summary Primary AS2031 diagnostic span check.
 * @topic Diagnostics
 */
// Expected diagnostic: AS2031 (Retired import from syntax rejected)
int32 Diag_78_AS2031_Primary()
{
	int32 Seed = 78;
	/** @range-begin diag_primary */UnknownSymbol_78/** @range-end diag_primary */ = Seed;
	return Seed;
}
/** @end */
/**
 * @begin secondary-diag
 * @summary Secondary AS2031 diagnostic span check.
 * @topic Diagnostics
 */
// Secondary range verification for AS2031
int32 Diag_78_AS2031_Secondary(int32 Input)
{
	/** @range-begin diag_secondary */MissingType_78/** @range-end diag_secondary */ BadVar = Input;
	return Input + 78;
}
/** @end */
