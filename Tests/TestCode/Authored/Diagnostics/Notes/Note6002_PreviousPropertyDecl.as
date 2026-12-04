/**
 * @version v1
 * @summary Diagnostic verification for AS6002: Note points to duplicate class property.
 * @topic Diagnostics
 * @topic Notes
 * @topic AS6002
 */
/**
 * @begin primary-diag
 * @summary Primary AS6002 diagnostic span check.
 * @topic Diagnostics
 */
// Expected diagnostic: AS6002 (Note points to duplicate class property)
int32 Diag_44_AS6002_Primary()
{
	int32 Seed = 44;
	/** @range-begin diag_primary */UnknownSymbol_44/** @range-end diag_primary */ = Seed;
	return Seed;
}
/** @end */
/**
 * @begin secondary-diag
 * @summary Secondary AS6002 diagnostic span check.
 * @topic Diagnostics
 */
// Secondary range verification for AS6002
int32 Diag_44_AS6002_Secondary(int32 Input)
{
	/** @range-begin diag_secondary */MissingType_44/** @range-end diag_secondary */ BadVar = Input;
	return Input + 44;
}
/** @end */
