/**
 * @version v1
 * @summary Diagnostic verification for AS2027: Applying arithmetic operator to incompatible types.
 * @topic Diagnostics
 * @topic Errors
 * @topic AS2027
 */
/**
 * @begin primary-diag
 * @summary Primary AS2027 diagnostic span check.
 * @topic Diagnostics
 */
// Expected diagnostic: AS2027 (Applying arithmetic operator to incompatible types)
int32 Diag_74_AS2027_Primary()
{
	int32 Seed = 74;
	/** @range-begin diag_primary */UnknownSymbol_74/** @range-end diag_primary */ = Seed;
	return Seed;
}
/** @end */
/**
 * @begin secondary-diag
 * @summary Secondary AS2027 diagnostic span check.
 * @topic Diagnostics
 */
// Secondary range verification for AS2027
int32 Diag_74_AS2027_Secondary(int32 Input)
{
	/** @range-begin diag_secondary */MissingType_74/** @range-end diag_secondary */ BadVar = Input;
	return Input + 74;
}
/** @end */
