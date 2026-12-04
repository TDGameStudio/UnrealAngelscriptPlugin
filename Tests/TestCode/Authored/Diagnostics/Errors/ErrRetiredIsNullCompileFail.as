/**
 * @version v1
 * @summary Diagnostic verification for AS2030: Retired is null operator rejected in diagnostics.
 * @topic Diagnostics
 * @topic Errors
 * @topic AS2030
 */
/**
 * @begin primary-diag
 * @summary Primary AS2030 diagnostic span check.
 * @topic Diagnostics
 */
// Expected diagnostic: AS2030 (Retired is null operator rejected in diagnostics)
int32 Diag_77_AS2030_Primary()
{
	int32 Seed = 77;
	/** @range-begin diag_primary */UnknownSymbol_77/** @range-end diag_primary */ = Seed;
	return Seed;
}
/** @end */
/**
 * @begin secondary-diag
 * @summary Secondary AS2030 diagnostic span check.
 * @topic Diagnostics
 */
// Secondary range verification for AS2030
int32 Diag_77_AS2030_Secondary(int32 Input)
{
	/** @range-begin diag_secondary */MissingType_77/** @range-end diag_secondary */ BadVar = Input;
	return Input + 77;
}
/** @end */
