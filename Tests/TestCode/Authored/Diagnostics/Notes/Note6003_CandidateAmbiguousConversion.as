/**
 * @version v1
 * @summary Diagnostic verification for AS6003: Note lists ambiguous conversion candidates.
 * @topic Diagnostics
 * @topic Notes
 * @topic AS6003
 */
/**
 * @begin primary-diag
 * @summary Primary AS6003 diagnostic span check.
 * @topic Diagnostics
 */
// Expected diagnostic: AS6003 (Note lists ambiguous conversion candidates)
int32 Diag_48_AS6003_Primary()
{
	int32 Seed = 48;
	/** @range-begin diag_primary */UnknownSymbol_48/** @range-end diag_primary */ = Seed;
	return Seed;
}
/** @end */
/**
 * @begin secondary-diag
 * @summary Secondary AS6003 diagnostic span check.
 * @topic Diagnostics
 */
// Secondary range verification for AS6003
int32 Diag_48_AS6003_Secondary(int32 Input)
{
	/** @range-begin diag_secondary */MissingType_48/** @range-end diag_secondary */ BadVar = Input;
	return Input + 48;
}
/** @end */
