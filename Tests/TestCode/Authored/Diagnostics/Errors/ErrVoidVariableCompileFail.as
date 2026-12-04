/**
 * @version v1
 * @summary Diagnostic verification for AS2018: Declaring a variable with void type.
 * @topic Diagnostics
 * @topic Errors
 * @topic AS2018
 */
/**
 * @begin primary-diag
 * @summary Primary AS2018 diagnostic span check.
 * @topic Diagnostics
 */
// Expected diagnostic: AS2018 (Declaring a variable with void type)
int32 Diag_65_AS2018_Primary()
{
	int32 Seed = 65;
	/** @range-begin diag_primary */UnknownSymbol_65/** @range-end diag_primary */ = Seed;
	return Seed;
}
/** @end */
/**
 * @begin secondary-diag
 * @summary Secondary AS2018 diagnostic span check.
 * @topic Diagnostics
 */
// Secondary range verification for AS2018
int32 Diag_65_AS2018_Secondary(int32 Input)
{
	/** @range-begin diag_secondary */MissingType_65/** @range-end diag_secondary */ BadVar = Input;
	return Input + 65;
}
/** @end */
