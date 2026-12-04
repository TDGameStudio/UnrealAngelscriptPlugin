/**
 * @version v1
 * @summary Diagnostic verification for AS2029: Parser recovers at semicolon to report later errors.
 * @topic Diagnostics
 * @topic Errors
 * @topic AS2029
 */
/**
 * @begin primary-diag
 * @summary Primary AS2029 diagnostic span check.
 * @topic Diagnostics
 */
// Expected diagnostic: AS2029 (Parser recovers at semicolon to report later errors)
int32 Diag_76_AS2029_Primary()
{
	int32 Seed = 76;
	/** @range-begin diag_primary */UnknownSymbol_76/** @range-end diag_primary */ = Seed;
	return Seed;
}
/** @end */
/**
 * @begin secondary-diag
 * @summary Secondary AS2029 diagnostic span check.
 * @topic Diagnostics
 */
// Secondary range verification for AS2029
int32 Diag_76_AS2029_Secondary(int32 Input)
{
	/** @range-begin diag_secondary */MissingType_76/** @range-end diag_secondary */ BadVar = Input;
	return Input + 76;
}
/** @end */
