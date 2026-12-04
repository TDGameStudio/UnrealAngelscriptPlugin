/**
 * @version v1
 * @summary Diagnostic verification for AS2016: Passing rvalue literal to &out parameter.
 * @topic Diagnostics
 * @topic Errors
 * @topic AS2016
 */
/**
 * @begin primary-diag
 * @summary Primary AS2016 diagnostic span check.
 * @topic Diagnostics
 */
// Expected diagnostic: AS2016 (Passing rvalue literal to &out parameter)
int32 Diag_63_AS2016_Primary()
{
	int32 Seed = 63;
	/** @range-begin diag_primary */UnknownSymbol_63/** @range-end diag_primary */ = Seed;
	return Seed;
}
/** @end */
/**
 * @begin secondary-diag
 * @summary Secondary AS2016 diagnostic span check.
 * @topic Diagnostics
 */
// Secondary range verification for AS2016
int32 Diag_63_AS2016_Secondary(int32 Input)
{
	/** @range-begin diag_secondary */MissingType_63/** @range-end diag_secondary */ BadVar = Input;
	return Input + 63;
}
/** @end */
