/**
 * @version v1
 * @summary Diagnostic verification for AS2024: Break statement outside loop or switch.
 * @topic Diagnostics
 * @topic Errors
 * @topic AS2024
 */
/**
 * @begin primary-diag
 * @summary Primary AS2024 diagnostic span check.
 * @topic Diagnostics
 */
// Expected diagnostic: AS2024 (Break statement outside loop or switch)
int32 Diag_71_AS2024_Primary()
{
	int32 Seed = 71;
	/** @range-begin diag_primary */UnknownSymbol_71/** @range-end diag_primary */ = Seed;
	return Seed;
}
/** @end */
/**
 * @begin secondary-diag
 * @summary Secondary AS2024 diagnostic span check.
 * @topic Diagnostics
 */
// Secondary range verification for AS2024
int32 Diag_71_AS2024_Secondary(int32 Input)
{
	/** @range-begin diag_secondary */MissingType_71/** @range-end diag_secondary */ BadVar = Input;
	return Input + 71;
}
/** @end */
