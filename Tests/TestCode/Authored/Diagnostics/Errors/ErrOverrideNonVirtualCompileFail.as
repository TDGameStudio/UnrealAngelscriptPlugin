/**
 * @version v1
 * @summary Diagnostic verification for AS2020: Using override on method with no base virtual.
 * @topic Diagnostics
 * @topic Errors
 * @topic AS2020
 */
/**
 * @begin primary-diag
 * @summary Primary AS2020 diagnostic span check.
 * @topic Diagnostics
 */
// Expected diagnostic: AS2020 (Using override on method with no base virtual)
int32 Diag_67_AS2020_Primary()
{
	int32 Seed = 67;
	/** @range-begin diag_primary */UnknownSymbol_67/** @range-end diag_primary */ = Seed;
	return Seed;
}
/** @end */
/**
 * @begin secondary-diag
 * @summary Secondary AS2020 diagnostic span check.
 * @topic Diagnostics
 */
// Secondary range verification for AS2020
int32 Diag_67_AS2020_Secondary(int32 Input)
{
	/** @range-begin diag_secondary */MissingType_67/** @range-end diag_secondary */ BadVar = Input;
	return Input + 67;
}
/** @end */
