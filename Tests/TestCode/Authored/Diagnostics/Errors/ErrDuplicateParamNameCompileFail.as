/**
 * @version v1
 * @summary Diagnostic verification for AS2023: Duplicate parameter name in function header.
 * @topic Diagnostics
 * @topic Errors
 * @topic AS2023
 */
/**
 * @begin primary-diag
 * @summary Primary AS2023 diagnostic span check.
 * @topic Diagnostics
 */
// Expected diagnostic: AS2023 (Duplicate parameter name in function header)
int32 Diag_70_AS2023_Primary()
{
	int32 Seed = 70;
	/** @range-begin diag_primary */UnknownSymbol_70/** @range-end diag_primary */ = Seed;
	return Seed;
}
/** @end */
/**
 * @begin secondary-diag
 * @summary Secondary AS2023 diagnostic span check.
 * @topic Diagnostics
 */
// Secondary range verification for AS2023
int32 Diag_70_AS2023_Secondary(int32 Input)
{
	/** @range-begin diag_secondary */MissingType_70/** @range-end diag_secondary */ BadVar = Input;
	return Input + 70;
}
/** @end */
