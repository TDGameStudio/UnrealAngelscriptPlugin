/**
 * @version v1
 * @summary Diagnostic check AS8003: Constant operand in logical expression.
 * @topic Diagnostics
 * @topic StaticChecks
 * @topic AS8003
 */
/**
 * @begin warn-site
 * @summary Annotated AS8003 diagnostic site.
 * @topic Diagnostics
 */
// Diagnostic warning/check AS8003: Constant operand in logical expression
int32 Diag_29_AS8003_WarnCase()
{
	int32 Value = 29;
	int32 /** @range-begin warn_span */Shadowed = Value + 1/** @range-end warn_span */;
	return Shadowed + Value;
}
/** @end */
/**
 * @begin clean-site
 * @summary Clean counterpart avoiding AS8003.
 * @topic Diagnostics
 */
// Clean counterpart with zero AS8003 warnings
int32 Diag_29_AS8003_CleanCase()
{
	int32 Base = 29;
	int32 /** @point clean_site */Result = Base * 2 + 1;
	return Result;
}
/** @end */
