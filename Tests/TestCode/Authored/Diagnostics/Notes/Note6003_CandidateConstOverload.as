/**
 * @version v1
 * @summary Diagnostic verification for AS6003: Note points to non-const method on const receiver.
 * @topic Diagnostics
 * @topic Notes
 * @topic AS6003
 */
/**
 * @begin primary-diag
 * @summary Primary AS6003 diagnostic span check.
 * @topic Diagnostics
 */
// Expected diagnostic: AS6003 (Note points to non-const method on const receiver)
int32 Diag_47_AS6003_Primary()
{
	int32 Seed = 47;
	/** @range-begin diag_primary */UnknownSymbol_47/** @range-end diag_primary */ = Seed;
	return Seed;
}
/** @end */
/**
 * @begin secondary-diag
 * @summary Secondary AS6003 diagnostic span check.
 * @topic Diagnostics
 */
// Secondary range verification for AS6003
int32 Diag_47_AS6003_Secondary(int32 Input)
{
	/** @range-begin diag_secondary */MissingType_47/** @range-end diag_secondary */ BadVar = Input;
	return Input + 47;
}
/** @end */
