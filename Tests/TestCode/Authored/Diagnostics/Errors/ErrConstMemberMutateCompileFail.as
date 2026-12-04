/**
 * @version v1
 * @summary Diagnostic verification for AS2015: Mutating field inside const method.
 * @topic Diagnostics
 * @topic Errors
 * @topic AS2015
 */
/**
 * @begin primary-diag
 * @summary Primary AS2015 diagnostic span check.
 * @topic Diagnostics
 */
// Expected diagnostic: AS2015 (Mutating field inside const method)
int32 Diag_62_AS2015_Primary()
{
	int32 Seed = 62;
	/** @range-begin diag_primary */UnknownSymbol_62/** @range-end diag_primary */ = Seed;
	return Seed;
}
/** @end */
/**
 * @begin secondary-diag
 * @summary Secondary AS2015 diagnostic span check.
 * @topic Diagnostics
 */
// Secondary range verification for AS2015
int32 Diag_62_AS2015_Secondary(int32 Input)
{
	/** @range-begin diag_secondary */MissingType_62/** @range-end diag_secondary */ BadVar = Input;
	return Input + 62;
}
/** @end */
