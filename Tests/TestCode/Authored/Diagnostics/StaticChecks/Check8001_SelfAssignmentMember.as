/**
 * @version v1
 * @summary Diagnostic check AS8001: Member field assigned to itself.
 * @topic Diagnostics
 * @topic StaticChecks
 * @topic AS8001
 */
/**
 * @begin warn-site
 * @summary Annotated AS8001 diagnostic site.
 * @topic Diagnostics
 */
// Diagnostic warning/check AS8001: Member field assigned to itself
int32 Diag_22_AS8001_WarnCase()
{
	int32 Value = 22;
	int32 /** @range-begin warn_span */Shadowed = Value + 1/** @range-end warn_span */;
	return Shadowed + Value;
}
/** @end */
/**
 * @begin clean-site
 * @summary Clean counterpart avoiding AS8001.
 * @topic Diagnostics
 */
// Clean counterpart with zero AS8001 warnings
int32 Diag_22_AS8001_CleanCase()
{
	int32 Base = 22;
	int32 /** @point clean_site */Result = Base * 2 + 1;
	return Result;
}
/** @end */
