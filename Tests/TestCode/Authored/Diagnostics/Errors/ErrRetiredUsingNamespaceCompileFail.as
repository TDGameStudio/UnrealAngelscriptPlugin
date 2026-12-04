/**
 * @version v1
 * @summary Diagnostic verification for AS2033: Unsupported using namespace directive rejected.
 * @topic Diagnostics
 * @topic Errors
 * @topic AS2033
 */
/**
 * @begin primary-diag
 * @summary Primary AS2033 diagnostic span check.
 * @topic Diagnostics
 */
// Expected diagnostic: AS2033 (Unsupported using namespace directive rejected)
int32 Diag_80_AS2033_Primary()
{
	int32 Seed = 80;
	/** @range-begin diag_primary */UnknownSymbol_80/** @range-end diag_primary */ = Seed;
	return Seed;
}
/** @end */
/**
 * @begin secondary-diag
 * @summary Secondary AS2033 diagnostic span check.
 * @topic Diagnostics
 */
// Secondary range verification for AS2033
int32 Diag_80_AS2033_Secondary(int32 Input)
{
	/** @range-begin diag_secondary */MissingType_80/** @range-end diag_secondary */ BadVar = Input;
	return Input + 80;
}
/** @end */
