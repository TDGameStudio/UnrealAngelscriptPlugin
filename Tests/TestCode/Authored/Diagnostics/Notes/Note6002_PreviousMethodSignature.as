/**
 * @version v1
 * @summary Diagnostic verification for AS6002: Note points to conflicting method signature.
 * @topic Diagnostics
 * @topic Notes
 * @topic AS6002
 */
/**
 * @begin primary-diag
 * @summary Primary AS6002 diagnostic span check.
 * @topic Diagnostics
 */
// Expected diagnostic: AS6002 (Note points to conflicting method signature)
int32 Diag_43_AS6002_Primary()
{
	int32 Seed = 43;
	/** @range-begin diag_primary */UnknownSymbol_43/** @range-end diag_primary */ = Seed;
	return Seed;
}
/** @end */
/**
 * @begin secondary-diag
 * @summary Secondary AS6002 diagnostic span check.
 * @topic Diagnostics
 */
// Secondary range verification for AS6002
int32 Diag_43_AS6002_Secondary(int32 Input)
{
	/** @range-begin diag_secondary */MissingType_43/** @range-end diag_secondary */ BadVar = Input;
	return Input + 43;
}
/** @end */
