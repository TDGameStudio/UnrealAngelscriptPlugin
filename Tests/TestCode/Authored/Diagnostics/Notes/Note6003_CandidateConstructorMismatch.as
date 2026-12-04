/**
 * @version v1
 * @summary Diagnostic verification for AS6003: Note lists candidate constructors.
 * @topic Diagnostics
 * @topic Notes
 * @topic AS6003
 */
/**
 * @begin primary-diag
 * @summary Primary AS6003 diagnostic span check.
 * @topic Diagnostics
 */
// Expected diagnostic: AS6003 (Note lists candidate constructors)
int32 Diag_46_AS6003_Primary()
{
	int32 Seed = 46;
	/** @range-begin diag_primary */UnknownSymbol_46/** @range-end diag_primary */ = Seed;
	return Seed;
}
/** @end */
/**
 * @begin secondary-diag
 * @summary Secondary AS6003 diagnostic span check.
 * @topic Diagnostics
 */
// Secondary range verification for AS6003
int32 Diag_46_AS6003_Secondary(int32 Input)
{
	/** @range-begin diag_secondary */MissingType_46/** @range-end diag_secondary */ BadVar = Input;
	return Input + 46;
}
/** @end */
