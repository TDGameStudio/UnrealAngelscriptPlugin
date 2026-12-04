/**
 * @version v1
 * @summary Diagnostic verification for AS2010: Accessing nonexistent member field.
 * @topic Diagnostics
 * @topic Errors
 * @topic AS2010
 */
/**
 * @begin primary-diag
 * @summary Primary AS2010 diagnostic span check.
 * @topic Diagnostics
 */
// Expected diagnostic: AS2010 (Accessing nonexistent member field)
int32 Diag_57_AS2010_Primary()
{
	int32 Seed = 57;
	/** @range-begin diag_primary */UnknownSymbol_57/** @range-end diag_primary */ = Seed;
	return Seed;
}
/** @end */
/**
 * @begin secondary-diag
 * @summary Secondary AS2010 diagnostic span check.
 * @topic Diagnostics
 */
// Secondary range verification for AS2010
int32 Diag_57_AS2010_Secondary(int32 Input)
{
	/** @range-begin diag_secondary */MissingType_57/** @range-end diag_secondary */ BadVar = Input;
	return Input + 57;
}
/** @end */
