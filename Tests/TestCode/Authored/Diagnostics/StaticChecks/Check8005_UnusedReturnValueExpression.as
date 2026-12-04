/**
 * @version v1
 * @summary Diagnostic check AS8005: Expression statement with no side effect.
 * @topic Diagnostics
 * @topic StaticChecks
 * @topic AS8005
 */
/**
 * @begin warn-site
 * @summary Annotated AS8005 diagnostic site.
 * @topic Diagnostics
 */
// Diagnostic warning/check AS8005: Expression statement with no side effect
int32 Diag_35_AS8005_WarnCase()
{
	int32 Value = 35;
	int32 /** @range-begin warn_span */Shadowed = Value + 1/** @range-end warn_span */;
	return Shadowed + Value;
}
/** @end */
/**
 * @begin clean-site
 * @summary Clean counterpart avoiding AS8005.
 * @topic Diagnostics
 */
// Clean counterpart with zero AS8005 warnings
int32 Diag_35_AS8005_CleanCase()
{
	int32 Base = 35;
	int32 /** @point clean_site */Result = Base * 2 + 1;
	return Result;
}
/** @end */
