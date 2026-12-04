/**
 * @version v1
 * @summary Diagnostic verification for AS2026: Direct cyclic class inheritance.
 * @topic Diagnostics
 * @topic Errors
 * @topic AS2026
 */
/**
 * @begin primary-diag
 * @summary Primary AS2026 diagnostic span check.
 * @topic Diagnostics
 */
// Expected diagnostic: AS2026 (Direct cyclic class inheritance)
int32 Diag_73_AS2026_Primary()
{
	int32 Seed = 73;
	/** @range-begin diag_primary */UnknownSymbol_73/** @range-end diag_primary */ = Seed;
	return Seed;
}
/** @end */
/**
 * @begin secondary-diag
 * @summary Secondary AS2026 diagnostic span check.
 * @topic Diagnostics
 */
// Secondary range verification for AS2026
int32 Diag_73_AS2026_Secondary(int32 Input)
{
	/** @range-begin diag_secondary */MissingType_73/** @range-end diag_secondary */ BadVar = Input;
	return Input + 73;
}
/** @end */
