/**
 * @version v1
 * @summary Diagnostic verification for AS2021: Inheriting from a final class.
 * @topic Diagnostics
 * @topic Errors
 * @topic AS2021
 */
/**
 * @begin primary-diag
 * @summary Primary AS2021 diagnostic span check.
 * @topic Diagnostics
 */
// Expected diagnostic: AS2021 (Inheriting from a final class)
int32 Diag_68_AS2021_Primary()
{
	int32 Seed = 68;
	/** @range-begin diag_primary */UnknownSymbol_68/** @range-end diag_primary */ = Seed;
	return Seed;
}
/** @end */
/**
 * @begin secondary-diag
 * @summary Secondary AS2021 diagnostic span check.
 * @topic Diagnostics
 */
// Secondary range verification for AS2021
int32 Diag_68_AS2021_Secondary(int32 Input)
{
	/** @range-begin diag_secondary */MissingType_68/** @range-end diag_secondary */ BadVar = Input;
	return Input + 68;
}
/** @end */
