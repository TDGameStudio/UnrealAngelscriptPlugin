/**
 * @version v1
 * @summary Diagnostic verification for AS2022: Redeclaring class with identical name.
 * @topic Diagnostics
 * @topic Errors
 * @topic AS2022
 */
/**
 * @begin primary-diag
 * @summary Primary AS2022 diagnostic span check.
 * @topic Diagnostics
 */
// Expected diagnostic: AS2022 (Redeclaring class with identical name)
int32 Diag_69_AS2022_Primary()
{
	int32 Seed = 69;
	/** @range-begin diag_primary */UnknownSymbol_69/** @range-end diag_primary */ = Seed;
	return Seed;
}
/** @end */
/**
 * @begin secondary-diag
 * @summary Secondary AS2022 diagnostic span check.
 * @topic Diagnostics
 */
// Secondary range verification for AS2022
int32 Diag_69_AS2022_Secondary(int32 Input)
{
	/** @range-begin diag_secondary */MissingType_69/** @range-end diag_secondary */ BadVar = Input;
	return Input + 69;
}
/** @end */
