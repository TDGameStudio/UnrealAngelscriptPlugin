/**
 * @version v1
 * @summary Diagnostic verification for AS6002: Note points to duplicate enum entry.
 * @topic Diagnostics
 * @topic Notes
 * @topic AS6002
 */
/**
 * @begin primary-diag
 * @summary Primary AS6002 diagnostic span check.
 * @topic Diagnostics
 */
// Expected diagnostic: AS6002 (Note points to duplicate enum entry)
int32 Diag_42_AS6002_Primary()
{
	int32 Seed = 42;
	/** @range-begin diag_primary */UnknownSymbol_42/** @range-end diag_primary */ = Seed;
	return Seed;
}
/** @end */
/**
 * @begin secondary-diag
 * @summary Secondary AS6002 diagnostic span check.
 * @topic Diagnostics
 */
// Secondary range verification for AS6002
int32 Diag_42_AS6002_Secondary(int32 Input)
{
	/** @range-begin diag_secondary */MissingType_42/** @range-end diag_secondary */ BadVar = Input;
	return Input + 42;
}
/** @end */
