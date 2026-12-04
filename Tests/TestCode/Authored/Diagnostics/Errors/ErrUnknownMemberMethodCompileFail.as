/**
 * @version v1
 * @summary Diagnostic verification for AS2011: Calling nonexistent member method.
 * @topic Diagnostics
 * @topic Errors
 * @topic AS2011
 */
/**
 * @begin primary-diag
 * @summary Primary AS2011 diagnostic span check.
 * @topic Diagnostics
 */
// Expected diagnostic: AS2011 (Calling nonexistent member method)
int32 Diag_58_AS2011_Primary()
{
	int32 Seed = 58;
	/** @range-begin diag_primary */UnknownSymbol_58/** @range-end diag_primary */ = Seed;
	return Seed;
}
/** @end */
/**
 * @begin secondary-diag
 * @summary Secondary AS2011 diagnostic span check.
 * @topic Diagnostics
 */
// Secondary range verification for AS2011
int32 Diag_58_AS2011_Secondary(int32 Input)
{
	/** @range-begin diag_secondary */MissingType_58/** @range-end diag_secondary */ BadVar = Input;
	return Input + 58;
}
/** @end */
