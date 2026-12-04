/**
 * @version v1
 * @summary Diagnostic check AS8004: Suspicious semicolon empty while body.
 * @topic Diagnostics
 * @topic StaticChecks
 * @topic AS8004
 */
/**
 * @begin warn-site
 * @summary Annotated AS8004 diagnostic site.
 * @topic Diagnostics
 */
// Diagnostic warning/check AS8004: Suspicious semicolon empty while body
int32 Diag_32_AS8004_WarnCase()
{
	int32 Value = 32;
	int32 /** @range-begin warn_span */Shadowed = Value + 1/** @range-end warn_span */;
	return Shadowed + Value;
}
/** @end */
/**
 * @begin clean-site
 * @summary Clean counterpart avoiding AS8004.
 * @topic Diagnostics
 */
// Clean counterpart with zero AS8004 warnings
int32 Diag_32_AS8004_CleanCase()
{
	int32 Base = 32;
	int32 /** @point clean_site */Result = Base * 2 + 1;
	return Result;
}
/** @end */
