/**
 * @version v1
 * @summary Diagnostic verification for AS2032: Retired #include directive rejected.
 * @topic Diagnostics
 * @topic Errors
 * @topic AS2032
 */
/**
 * @begin primary-diag
 * @summary Primary AS2032 diagnostic span check.
 * @topic Diagnostics
 */
// Expected diagnostic: AS2032 (Retired #include directive rejected)
int32 Diag_79_AS2032_Primary()
{
	int32 Seed = 79;
	/** @range-begin diag_primary */UnknownSymbol_79/** @range-end diag_primary */ = Seed;
	return Seed;
}
/** @end */
/**
 * @begin secondary-diag
 * @summary Secondary AS2032 diagnostic span check.
 * @topic Diagnostics
 */
// Secondary range verification for AS2032
int32 Diag_79_AS2032_Secondary(int32 Input)
{
	/** @range-begin diag_secondary */MissingType_79/** @range-end diag_secondary */ BadVar = Input;
	return Input + 79;
}
/** @end */
