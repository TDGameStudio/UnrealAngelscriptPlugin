/**
 * @version v1
 * @summary Diagnostic check AS8002: Ternary true and false arms are identical.
 * @topic Diagnostics
 * @topic StaticChecks
 * @topic AS8002
 */
/**
 * @begin warn-site
 * @summary Annotated AS8002 diagnostic site.
 * @topic Diagnostics
 */
// Diagnostic warning/check AS8002: Ternary true and false arms are identical
int32 Diag_25_AS8002_WarnCase()
{
	int32 Value = 25;
	int32 /** @range-begin warn_span */Shadowed = Value + 1/** @range-end warn_span */;
	return Shadowed + Value;
}
/** @end */
/**
 * @begin clean-site
 * @summary Clean counterpart avoiding AS8002.
 * @topic Diagnostics
 */
// Clean counterpart with zero AS8002 warnings
int32 Diag_25_AS8002_CleanCase()
{
	int32 Base = 25;
	int32 /** @point clean_site */Result = Base * 2 + 1;
	return Result;
}
/** @end */
